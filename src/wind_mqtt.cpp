#include <Arduino.h>
#include <WiFi.h>
#include "station_web.h"
extern "C" {
#include <mbedtls/constant_time.h>
}
#include <lwip/netdb.h>
#include <mqtt_client.h>
#include <atomic>
#include <time.h>
#include "mqtt_identity.h"
#include "wind_payload.h"

// Only resolve this broker through its authenticated LAN announcement.
// ESP-TLS still verifies the original hostname and certificate chain.
static std::atomic<uint32_t> brokerAddress(0);
bool announceBroker(const char* auth,uint32_t address){
    constexpr char expected[]="Bearer " BROKER_DISCOVERY_KEY;
    if(strlen(auth)!=sizeof(expected)-1 ||
       mbedtls_ct_memcmp(auth,expected,sizeof(expected)-1)!=0) return false;
    uint32_t mask=WiFi.subnetMask();
    if(!mask || !address || ((address^uint32_t(WiFi.localIP()))&mask)) return false;
    brokerAddress.store(address);
    return true;
}

extern "C" int __real_lwip_getaddrinfo(const char*, const char*, const addrinfo*, addrinfo**);
extern "C" int __wrap_lwip_getaddrinfo(const char* name, const char* service,
                                      const addrinfo* hints, addrinfo** result){
    if(name && !strcasecmp(name,brokerName) && WiFi.status()==WL_CONNECTED){
        uint32_t address=brokerAddress.load();
        uint32_t mask=WiFi.subnetMask();
        if(address && mask && !((address^uint32_t(WiFi.localIP()))&mask)){
            String ip=IPAddress(address).toString();
            return __real_lwip_getaddrinfo(ip.c_str(),service,hints,result);
        }
    }
    return __real_lwip_getaddrinfo(name,service,hints,result);
}

namespace {
constexpr char windTopic[]="vutc/weather/wind";
constexpr char stateTopic[]="vutc/weather/status";
std::atomic<bool> connected(false);
std::atomic<unsigned> drops(0);
QueueHandle_t latest=nullptr;

void onEvent(void*,esp_event_base_t,int32_t id,void* arg){
    if(id==MQTT_EVENT_CONNECTED) connected=true;
    if((id==MQTT_EVENT_DISCONNECTED || id==MQTT_EVENT_ERROR) && connected.exchange(false)) ++drops;
    if(id==MQTT_EVENT_ERROR){
        auto err=static_cast<esp_mqtt_event_handle_t>(arg)->error_handle;
        if(err && Serial) Serial.printf("MQTT error type=%d tls=%d flags=%d socket=%d\n",
            int(err->error_type),int(err->esp_tls_last_esp_err),err->esp_tls_cert_verify_flags,err->esp_transport_sock_errno);
    }
}

// Keep DNS, TLS and blocking writes off the Modbus/HTTP loop. Only the newest sample survives.
void sendTask(void*){
    while(WiFi.status()!=WL_CONNECTED) vTaskDelay(pdMS_TO_TICKS(250));
    configTime(0,0,"pool.ntp.org","time.google.com");
    esp_mqtt_client_config_t config={};
    config.host=brokerName;
    config.port=8883;
    config.transport=MQTT_TRANSPORT_OVER_SSL;
    config.cert_pem=mqttCA;
    config.client_cert_pem=mqttCert;
    config.client_key_pem=mqttKey;
    config.client_id="vutc-esp32s3";
    config.keepalive=15;
    config.reconnect_timeout_ms=5000;
    config.network_timeout_ms=5000;
    config.lwt_topic=stateTopic;
    config.lwt_msg="offline";
    config.lwt_qos=1;
    config.lwt_retain=1;
    auto client=esp_mqtt_client_init(&config);
    if(!client || esp_mqtt_client_register_event(client,MQTT_EVENT_ANY,onEvent,nullptr)!=ESP_OK ||
       esp_mqtt_client_start(client)!=ESP_OK){
        Serial.println("MQTT startup failed");
        vTaskDelete(nullptr);
        return;
    }
    wind::Sample s;
    while(xQueueReceive(latest,&s,portMAX_DELAY)==pdTRUE){
        if(!connected || millis()-s.taken>1500) continue;
        char utc[40]="null",payload[224];
        timeval now;
        gettimeofday(&now,nullptr);
        if(now.tv_sec>1704067200){
            tm tmUtc={};
            gmtime_r(&now.tv_sec,&tmUtc);
            auto n=strftime(utc,sizeof utc,"\"%Y-%m-%dT%H:%M:%S",&tmUtc);
            snprintf(utc+n,sizeof utc-n,".%03ldZ\"",(long)now.tv_usec/1000);
        }
        s.json(payload,sizeof payload,utc);
        if(esp_mqtt_client_publish(client,windTopic,payload,0,0,0)>=0)
            esp_mqtt_client_publish(client,stateTopic,s.status(),0,0,1);
    }
    vTaskDelete(nullptr);
}
}

unsigned mqttDrops(){return drops.load();}
bool mqttConnected(){return connected.load();}
void startWindMqtt(){
    latest=xQueueCreate(1,sizeof(wind::Sample));
    if(!latest || xTaskCreate(sendTask,"wind-pub",6144,nullptr,1,nullptr)!=pdPASS)
        Serial.println("MQTT task unavailable");
}
void queueWind(int speed,int degrees,uint32_t now){
    wind::Sample sample{speed,degrees,now};
    if(latest) xQueueOverwrite(latest,&sample);
}
