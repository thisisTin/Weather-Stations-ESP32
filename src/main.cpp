#include <Arduino.h>
#include <WiFi.h>
#include "station_web.h"
#include <ESPmDNS.h>
#include "modbus.h"
#include "secrets.h"

void startWindMqtt();
void queueWind(int speed,int degrees,uint32_t now);

constexpr char host[]="weatherstation";
constexpr uint32_t period=1000, responseWindow=350;
uint8_t tx[8];


template<size_t N> void hexDump(const uint8_t* p, size_t n, char (&s)[N]) {
    const char* hex="0123456789ABCDEF";
    size_t j=0;
    for(size_t i=0;i<n && j+3<N;++i){
        if(i) s[j++]=' ';
        s[j++]=hex[p[i]>>4]; s[j++]=hex[p[i]&15];
    }
    s[j]=0;
}

class Link {
    HardwareSerial& uart;
    const int rx, di, enable;
    bool pending=false;
    uint32_t due=0, started=0, lastByte=0, lastOK=0;
    uint32_t good=0, lost=0, crcErrors=0, invalid=0;
    uint16_t raw=0;
    rika::Result result=rika::WAITING;
    uint8_t buf[32];
    size_t n=0;
    char frame[100]={};
    void finish(uint32_t now) {
        pending=false;
        result=rika::decode(buf,n,raw);
        hexDump(buf,n,frame);
        if(result==rika::OK) { ++good; lastOK=now; }
        else if(result==rika::TIMEOUT) ++lost;
        else if(result==rika::BAD_CRC) ++crcErrors;
        else ++invalid;
    }
public:
    Link(HardwareSerial& serial,int rxPin,int txPin,int dirPin)
        :uart(serial),rx(rxPin),di(txPin),enable(dirPin) {}
    void begin(uint32_t delayMs){
        pinMode(enable,OUTPUT); digitalWrite(enable,LOW);
        uart.begin(rika::baud,SERIAL_8N1,rx,di);
        due=millis()+delayMs;
    }
    void tick(){
        uint32_t now=millis();
        if(!pending){
            if(int32_t(now-due)<0) return;
            due=now+period;
            for(int i=uart.available();i>0;--i) uart.read();
            n=0;
            digitalWrite(enable,HIGH);
            delayMicroseconds(60);
            uart.write(tx,sizeof tx);
            uart.flush(true); // Wait for final stop bit before turning the RS485 driver off.
            digitalWrite(enable,LOW);
            started=millis();
            pending=true;
            return;
        }
        for(int i=uart.available();i>0;--i){
            int b=uart.read();
            if(b<0) break;
            if(n<sizeof buf) buf[n++]=uint8_t(b);
            lastByte=millis();
        }
        now=millis();
        if((n && now-lastByte>=8) || now-started>=responseWindow) finish(now);
    }
    int fresh(uint32_t now,uint16_t maximum) const {
        return good && result==rika::OK && now-lastOK<2500 && raw<=maximum ? int(raw) : -1;
    }
    void snapshot(LinkStats& out) const {
        out={good,lost,crcErrors,invalid,lastOK,raw,result,{}};
        strlcpy(out.frame,frame,sizeof out.frame);
    }
};

// Order is RX, TX, DE + /RE. The two slaves can both use ID 1 on independent buses.
Link windSpeed(Serial1,18,17,4);
Link windDirection(Serial2,16,15,5);

void refreshWeb(){
    StationStats snapshot{};
    windSpeed.snapshot(snapshot.speed);
    windDirection.snapshot(snapshot.direction);
    hexDump(tx,sizeof tx,snapshot.query);
    updateWeb(snapshot);
}

// Try one SSID at a time without waiting in the Modbus loop.
// Existing single-network secrets.h files still work.
#ifndef WIFI_SSIDS
#define WIFI_SSIDS WIFI_SSID
#endif
constexpr const char* networks[]={WIFI_SSIDS};
constexpr size_t networkCount=sizeof(networks)/sizeof(networks[0]);
static_assert(networkCount>0,"Configure at least one Wi-Fi network");
constexpr uint32_t connectWindowMs=10000;
size_t networkIndex=0;
bool online=false;
uint32_t attempt=0;

void connectNetwork(){
    attempt=millis();
    WiFi.begin(networks[networkIndex],WIFI_PASS);
}

void network(){
    const uint32_t now=millis();
    if(WiFi.status()==WL_CONNECTED){
        if(!online){
            startWeb();
            if(MDNS.begin(host)) MDNS.addService("http","tcp",80);
            online=true;
        }
    } else if(online){
        MDNS.end();
        online=false;
        connectNetwork(); // Retry the last working network once after a drop.
    } else if(now-attempt>=connectWindowMs){
        networkIndex=(networkIndex+1)%networkCount;
        connectNetwork();
    }
}
void setup(){
    Serial.begin(115200);  // Optional USB diagnostics. No wait for a computer.
    rika::request(tx);
    windSpeed.begin(500);
    windDirection.begin(1000);
    refreshWeb();
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.setHostname(host);
    WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
    WiFi.setAutoReconnect(false); // Only network() schedules retries.
    connectNetwork();
    startWindMqtt();
    vTaskPrioritySet(nullptr,2); // Keep UART timing ahead of HTTPS sign-in.
}
void loop(){
    windSpeed.tick();
    windDirection.tick();
    static uint32_t nextSample=1400;
    const uint32_t now=millis();
    if(int32_t(now-nextSample)>=0){
        nextSample=now+period;
        queueWind(windSpeed.fresh(now,450),windDirection.fresh(now,360),now);
    }
    static uint32_t lastWeb=0;
    if(now-lastWeb>=50){ refreshWeb(); lastWeb=now; }
    network();
    static uint32_t logTime=0;
    if(millis()-logTime>=2500 && Serial){
        logTime=millis();
        Serial.printf("Weatherstation | WiFi=%d | SSID=%s | IP=%s | RSSI=%d | PSRAM=%u | MQTT=%d | up=%lus\n",
          int(WiFi.status()),WiFi.SSID().c_str(),WiFi.localIP().toString().c_str(),int(WiFi.RSSI()),
          unsigned(ESP.getPsramSize()),int(mqttConnected()),millis()/1000UL);
    }
    delay(1);
}
