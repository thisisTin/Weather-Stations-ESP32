#pragma once
#include <stdint.h>
#include <stddef.h>

namespace rika {
constexpr uint8_t address = 1;
constexpr unsigned long baud = 9600;
// RK110-02 / RK100-02 V5.0 sec. 7.1: read one holding register starting at zero.
inline uint16_t crc16(const uint8_t *data, size_t count) {
    uint16_t crc = 0xffff;
    while (count--) {
        crc ^= *data++;
        for (int bit=0; bit<8; ++bit) {
            crc = (crc & 1) ? ((crc >> 1) ^ 0xa001) : (crc >> 1);
        }
    }
    return crc;
}
inline void request(uint8_t (&out)[8]) {
    out[0]=address; out[1]=3; out[2]=out[3]=out[4]=0; out[5]=1;
    const auto crc=crc16(out,6);
    out[6]=crc & 0xff; out[7]=crc >> 8;
}
enum Result { OK, TIMEOUT, BAD_FRAME, BAD_CRC, EXCEPTION, WAITING };
inline const char *label(Result r) {
    static const char* const names[]={"ok","timeout","frame","crc","exception","waiting"};
    return names[r];
}
inline Result decode(const uint8_t *p, size_t n, uint16_t &value) {
    if (!n) return TIMEOUT;
    if ((n!=7 && n!=5) || p[0]!=address) return BAD_FRAME;
    const uint16_t crc=crc16(p,n-2);
    if (p[n-2]!=(crc & 0xff) || p[n-1]!=(crc >> 8)) return BAD_CRC;
    if (n==5 && p[1]==0x83) return EXCEPTION;
    if (n!=7 || p[1]!=3 || p[2]!=2) return BAD_FRAME;
    value=(uint16_t(p[3])<<8) | p[4];
    return OK;
}
}
