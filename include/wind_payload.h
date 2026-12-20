#pragma once
#include <stdint.h>
#include <stdio.h>

namespace wind {
struct Sample {
    int speed;  // tenths of m/s or -1
    int degrees;
    uint32_t taken;
    const char *status() const {
        if (speed < 0 && degrees < 0) return "no_data";
        return speed < 0 || degrees < 0 ? "partial" : "online";
    }
    unsigned level() const {
        const int minimum[] = {3,16,34,55,80,108,139,172,208,245,285,327};
        unsigned result=0;
        for (int threshold : minimum) if (speed>=threshold) ++result;
        return result;
    }
    void json(char *out, size_t capacity, const char *utcJson) const {
        char ms[12]="null", angle[12]="null", bft[8]="null";
        if (speed >= 0) {
            snprintf(ms,sizeof ms,"%d.%d",speed/10,speed%10);
            snprintf(bft,sizeof bft,"%u",level());
        }
        if (degrees>=0) snprintf(angle,sizeof angle,"%d",degrees);
        snprintf(out,capacity,
            R"({"ts":%s,"status":"%s","speed_ms":%s,"direction_deg":%s,"beaufort":%s,"source":"esp32-s3","uptime_ms":%lu})",
            utcJson,status(),ms,angle,bft,(unsigned long)taken);
    }
};
}
