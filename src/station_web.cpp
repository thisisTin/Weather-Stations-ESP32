#include <Arduino.h>
#include <WiFi.h>
#include <esp_https_server.h>
#include <lwip/sockets.h>
#include <atomic>
#include <mbedtls/pkcs5.h>
extern "C" {
#include <mbedtls/constant_time.h>
}
#include <mbedtls/platform_util.h>
#include "station_web.h"
#include "dashboard.h"
#include "developer.h"
#include "dev_identity.h"

namespace {
httpd_handle_t publicServer=nullptr, devServer=nullptr;
portMUX_TYPE guard=portMUX_INITIALIZER_UNLOCKED;
StationStats latest{};
std::atomic<unsigned> disconnects(0),reason(0);

StationStats readStats(){
    StationStats s;
    portENTER_CRITICAL(&guard);
    s=latest;
    portEXIT_CRITICAL(&guard);
    return s;
}
esp_err_t send(httpd_req_t* req,const char* type,const char* body,const char* status="200 OK"){
    httpd_resp_set_status(req,status);
    httpd_resp_set_type(req,type);
    httpd_resp_set_hdr(req,"Cache-Control","no-store");
    httpd_resp_set_hdr(req,"X-Content-Type-Options","nosniff");
    httpd_resp_set_hdr(req,"X-Frame-Options","DENY");
    httpd_resp_set_hdr(req,"Referrer-Policy","no-referrer");
    return httpd_resp_sendstr(req,body);
}
const char *plain="text/plain; charset=utf-8";
const char *html="text/html; charset=utf-8";
void portJson(const LinkStats& p,uint32_t now,char *out,size_t size,const char* pins){
    char value[10]="null",age[16]="null";
    if(p.good){
        uint32_t elapsed=now-p.lastOK;
        snprintf(age,sizeof age,"%lu",(unsigned long)elapsed);
        if(p.status==rika::OK && elapsed<2500) snprintf(value,sizeof value,"%u",unsigned(p.raw));
    }
    if(!pins){
        snprintf(out,size,R"({"value":%s})",value);
        return;
    }
    snprintf(out,size,R"({"value":%s,"age":%s,"status":"%s","ok":%lu,"timeouts":%lu,"crc":%lu,"invalid":%lu,"rx":"%s","pins":"%s"})",
        value,age,rika::label(p.status),(unsigned long)p.good,(unsigned long)p.lost,
        (unsigned long)p.crcErrors,(unsigned long)p.invalid,p.frame,pins);
}
esp_err_t readings(httpd_req_t* req,bool dev){
    StationStats s=readStats();
    uint32_t now=millis();
    char one[340],two[340],data[1100],extra[240]={};
    portJson(s.speed,now,one,sizeof one,dev?"TX 17 · RX 18 · DE/RE 4":nullptr);
    portJson(s.direction,now,two,sizeof two,dev?"TX 15 · RX 16 · DE/RE 5":nullptr);
    if(dev) snprintf(extra,sizeof extra,R"("bus":"9600 baud · 8N1 · Device ID 1 · FC03 · Register 0","tx":"%s","wifiDrops":%u,"reason":%u,"mqttDrops":%u,)",
        s.query,disconnects.load(),reason.load(),mqttDrops());
    snprintf(data,sizeof data,
        R"({%s"ip":"%s","rssi":%d,"uptime":%lu,"mqtt":%s,"ports":[%s,%s]})",
        extra,WiFi.localIP().toString().c_str(),int(WiFi.RSSI()),now/1000UL,mqttConnected()?"true":"false",one,two);
    return send(req,"application/json",data);
}

// These handlers run serially on the HTTPS task. Tokens are memory-only.
struct Session {char bearer[40]; int64_t until;};
Session sessions[3]={};
unsigned nextSlot=0,failures=0;
int64_t retryAfter=0;
bool validPassword(const char* password,size_t n){
    mbedtls_md_context_t md;
    mbedtls_md_init(&md);
    unsigned char hash[sizeof devVerifier]={};
    bool ok=mbedtls_md_setup(&md,mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),1)==0 &&
        mbedtls_pkcs5_pbkdf2_hmac(&md,(const unsigned char*)password,n,devSalt,sizeof devSalt,devRounds,sizeof hash,hash)==0 &&
        mbedtls_ct_memcmp(hash,devVerifier,sizeof hash)==0;
    mbedtls_md_free(&md);
    mbedtls_platform_zeroize(hash,sizeof hash);
    return ok;
}
esp_err_t login(httpd_req_t* req){
    if(esp_timer_get_time()<retryAfter)
        return send(req,plain,"Try again later","429 Too Many Requests");
    if(!req->content_len || req->content_len>64)
        return send(req,plain,"Invalid request","400 Bad Request");
    char password[64]={};
    size_t got=0;
    while(got<req->content_len){
        int n=httpd_req_recv(req,password+got,req->content_len-got);
        if(n<=0){ mbedtls_platform_zeroize(password,sizeof password); return ESP_FAIL; }
        got+=n;
    }
    bool ok=validPassword(password,got);
    mbedtls_platform_zeroize(password,sizeof password);
    if(!ok){
        if(++failures>=5){failures=0; retryAfter=esp_timer_get_time()+60000000;}
        return send(req,plain,"Access denied","401 Unauthorized");
    }
    failures=0;
    Session &s=sessions[nextSlot++%3];
    snprintf(s.bearer,sizeof s.bearer,"Bearer %08lx%08lx%08lx%08lx",
        (unsigned long)esp_random(),(unsigned long)esp_random(),(unsigned long)esp_random(),(unsigned long)esp_random());
    s.until=esp_timer_get_time()+900000000LL;
    return send(req,plain,s.bearer+7);
}
// The peer address comes from the TLS connection, never from user input.
esp_err_t brokerAddressUpdate(httpd_req_t* req){
    char auth[64]={};
    sockaddr_storage peer{};
    socklen_t len=sizeof peer;
    if(httpd_req_get_hdr_value_str(req,"Authorization",auth,sizeof auth)!=ESP_OK ||
       getpeername(httpd_req_to_sockfd(req),(sockaddr*)&peer,&len)!=0)
        return send(req,plain,"Access denied","403 Forbidden");
    uint32_t address=0;
    if(peer.ss_family==AF_INET) address=((sockaddr_in*)&peer)->sin_addr.s_addr;
    else if(peer.ss_family==AF_INET6){
        const auto& ip=((sockaddr_in6*)&peer)->sin6_addr;
        const uint8_t v4Prefix[12]={0,0,0,0,0,0,0,0,0,0,255,255};
        if(memcmp(ip.s6_addr,v4Prefix,12)==0) memcpy(&address,&ip.s6_addr[12],4);
    }
    if(!announceBroker(auth,address))
        return send(req,plain,"Access denied","403 Forbidden");
    return send(req,plain,mqttConnected()?"connected":"waiting");
}
esp_err_t guarded(httpd_req_t* req){
    char auth[40]={};
    if(httpd_req_get_hdr_value_str(req,"Authorization",auth,sizeof auth)==ESP_OK){
        for(auto& s:sessions){
            if(s.until>esp_timer_get_time() && mbedtls_ct_memcmp(auth,s.bearer,sizeof auth)==0){
                if(req->method==HTTP_POST){s={};return send(req,plain,"Locked");}
                return readings(req,true);
            }
        }
    }
    return send(req,plain,"Authentication required","401 Unauthorized");
}
void route(httpd_handle_t server,const char *path,httpd_method_t method,esp_err_t (*fn)(httpd_req_t*)){
    httpd_uri_t uri={};
    uri.uri=path;
    uri.method=method;
    uri.handler=fn;
    ESP_ERROR_CHECK(httpd_register_uri_handler(server,&uri));
}
}

void updateWeb(const StationStats& stats){
    portENTER_CRITICAL(&guard);
    latest=stats;
    portEXIT_CRITICAL(&guard);
}

void startWeb(){
    static bool watching=false;
    if(!watching){
        WiFi.onEvent([](WiFiEvent_t,WiFiEventInfo_t info){
            reason=info.wifi_sta_disconnected.reason;
            ++disconnects;
        },ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
        watching=true;
    }
    if(!publicServer){
        httpd_config_t conf=HTTPD_DEFAULT_CONFIG();
        conf.max_open_sockets=5;
        conf.stack_size=8192;
        conf.lru_purge_enable=true;
        conf.recv_wait_timeout=1;
        conf.send_wait_timeout=2;
        if(httpd_start(&publicServer,&conf)==ESP_OK){
            route(publicServer,"/",HTTP_GET,[](httpd_req_t* r){return send(r,html,dashboard);});
            route(publicServer,"/api/wind",HTTP_GET,[](httpd_req_t* r){return readings(r,false);});
            route(publicServer,"/dev",HTTP_GET,[](httpd_req_t* r){
                String url="https://"+WiFi.localIP().toString()+"/dev";
                httpd_resp_set_hdr(r,"Location",url.c_str());
                return send(r,plain,"Use HTTPS","302 Found");
            });
        }
    }
    if(!devServer){
        httpd_ssl_config_t conf=HTTPD_SSL_CONFIG_DEFAULT();
        // Run TLS and the password check below the sensor loop, off the Wi-Fi core.
        conf.httpd.core_id=1;
        conf.httpd.task_priority=1;
        conf.httpd.ctrl_port=32769;
        conf.httpd.stack_size=12288;
        conf.httpd.max_open_sockets=2;
        conf.httpd.recv_wait_timeout=4;
        conf.httpd.send_wait_timeout=4;
        conf.cacert_pem=(const uint8_t*)devCert;
        conf.cacert_len=sizeof devCert;
        conf.prvtkey_pem=(const uint8_t*)devKey;
        conf.prvtkey_len=sizeof devKey;
        if(httpd_ssl_start(&devServer,&conf)==ESP_OK){
            route(devServer,"/dev",HTTP_GET,[](httpd_req_t* r){return send(r,html,developerPage);});
            route(devServer,"/broker",HTTP_POST,brokerAddressUpdate);
            route(devServer,"/login",HTTP_POST,login);
            route(devServer,"/api/dev",HTTP_GET,guarded);
            route(devServer,"/logout",HTTP_POST,guarded);
        }
    }
}
