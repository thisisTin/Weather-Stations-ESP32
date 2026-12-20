#include "modbus.h"
#include <cassert>
#include <cstdio>
#include <cstring>
int main(){
    using namespace rika;
    uint8_t tx[8], expected[]={1,3,0,0,0,1,0x84,0x0a};
    request(tx); assert(!memcmp(tx,expected,8));
    uint8_t p[]={1,3,2,0,0xb4,0xb8,0x33}; uint16_t value=0;
    assert(decode(p,7,value)==OK && value==180);
    assert(decode(p,0,value)==TIMEOUT);
    assert(decode(p,4,value)==BAD_FRAME);
    p[4]^=1; assert(decode(p,7,value)==BAD_CRC);
    p[0]=2; assert(decode(p,7,value)==BAD_FRAME);
    uint8_t bad[]={1,0x83,2,0xc0,0xf1};
    assert(decode(bad,5,value)==EXCEPTION);
    for(int x=0;x<=450;++x) {
        uint8_t d[]={1,3,2,uint8_t(x>>8),uint8_t(x),0,0};
        auto crc=crc16(d,5); d[5]=crc&255; d[6]=crc>>8;
        assert(decode(d,7,value)==OK && value==x);
    }
    puts("PASS: RK request/reply, CRC, timeout, truncated/wrong ID, exception, 0..450.");
}
