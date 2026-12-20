#pragma once
#include <stdint.h>
#include "modbus.h"

struct LinkStats {
    uint32_t good, lost, crcErrors, invalid, lastOK;
    uint16_t raw;
    rika::Result status;
    char frame[100];
};
struct StationStats {
    LinkStats speed, direction;
    char query[26];
};
void updateWeb(const StationStats& stats);
void startWeb();
bool mqttConnected();
unsigned mqttDrops();
bool announceBroker(const char* auth,uint32_t address);
