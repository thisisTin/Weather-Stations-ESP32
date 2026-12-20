#include <initializer_list>
#include <cassert>
#include <cstring>
#include "wind_payload.h"
int main(){
    for(int v=0;v<=450;v++){
        wind::Sample s{v,288,1000};
        unsigned expected=0;
        for(int limit : {2,15,33,54,79,107,138,171,207,244,284,326}) if(v>limit) ++expected;
        assert(s.level()==expected);
        assert(!strcmp(s.status(),"online"));
    }
    char out[224];
    for(auto s : {wind::Sample{41,28,2010},wind::Sample{-1,0,3000},wind::Sample{0,-1,4000},wind::Sample{-1,-1,5000}}){
        s.json(out,sizeof out,"null");
        puts(out);
    }
}
