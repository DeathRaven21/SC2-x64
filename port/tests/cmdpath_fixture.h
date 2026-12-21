#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace cmdpath {
using U=std::uint32_t;
using B=std::uint8_t;
using H=std::uint16_t;
constexpr U width=17,height=9,area=width*height,layers=7;
inline void Show(U value) { std::printf("%x,",unsigned(value)); }
struct Data {
    H heights[area]{};
    B regions[layers][area]{},costs[layers][area]{};
    int x,z,originX,originZ;
    U type,mode,lookup;
    bool water,check;
    float level;
    B limit;
};

template<class Test>
int Run(int argc,char** argv) {
    Data d;
    Test test;
    U seed=0x4e93;
    auto next=[&]{seed=1664525*seed+1013904223;return seed;};
    for (U j=0;j<area;++j) {
        d.heights[j]=next()>>16;
        for (U k=0;k<layers;++k) {
            U r=next();
            d.regions[k][j]=(r&4) ? B(r>>24) : 0xff;
            d.costs[k][j]=B(r>>13);
        }
    }
    for (int i=0;i<(argc>1?std::atoi(argv[1]):8192);++i) {
        U v=next();
        d.x=int((v>>3)%(width+5))-2;d.z=int((v>>15)%(height+5))-2;
        d.originX=int(v%7)-3;d.originZ=int((v>>6)%5)-2;
        if (i%17==0) d.x+=65536;
        if (i%31==0) d.z+=32768;
        if (i%37==0) d.x=-65536;
        d.limit=(v&128)?B(v>>24):B(i%3==0?0:i%3==1?254:255);
        d.type=(v>>16)%8;d.mode=(v>>13)%11;d.lookup=next()%260;
        d.water=v&1;d.check=v&2;
        d.level=(i%5==0 && unsigned(d.x)<width && unsigned(d.z)<height)
            ? float(d.heights[d.z*width+d.x])/128.f : float(next()>>16)/128.f;
        test.Query(d);
        std::puts("");
    }
    return 0;
}
} // namespace cmdpath
