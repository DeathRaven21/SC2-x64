#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace weapontarget {
using U=std::uint32_t;
using B=std::uint8_t;
constexpr int size=8,layers=7;
inline void Note(bool value) { std::putchar(value?'1':'0'); }
inline void ValidateName(const char* name) {
    if (std::strcmp(name,"STRUCTURE")) std::abort();
    std::putchar('s');
}
struct Sample {
    U ordinal,layer,flags,path,rule,deny,only;
    bool ignore,active,above,below,noGround,wet,missing,structure;
    float x,y,z,level;
    B cost,region;
    Sample(U i,U a,U b) {
        const U ids[]={0,1,31,32,63,64,65,127,128,1023,1024,16380};
        ordinal=ids[(b>>8)%12];
        layer=1u<<((a>>8)%5);
        if (i%10==0) layer=2;
        if (i%57==0) layer=0;
        flags=i%3 ? 127 : b&31;
        path=i%2 ? 6 : (a>>3)%8;
        rule=(b>>21)%7;deny=(a>>12)%5;only=(a>>15)%5;
        ignore=a&1;active=a&2;above=a&4;below=a&8;
        noGround=(a>>20)%6==0;wet=(a>>23)%6!=0;
        missing=(i%19==0 && layer!=2);structure=(b>>4)%5==0;
        x=i%23==0 ? -1.1f : i%17==0 ? -0.2f : float((b>>14)%7)+0.75f;
        z=float((a>>20)%7)+0.5f;
        level=4+float(int((b>>19)%3)-1);
        y=level+float(int((a>>27)%3)-1);
        cost=B(252+(a>>30));region=(b&8)?0:255;
    }
};
template<class T>
int Cases(int argc,char** argv) {
    U state=0x912ef57;
    auto next=[&]{ return state=1664525*state+1013904223; };
    int count=argc>1 ? std::atoi(argv[1]):8192;
    T game;
    for (int i=0;i<count;++i) {
        U a=next(),b=next();
        Sample d(i,a,b);
        game.Prepare(d);
        for (int kind=0;kind<5;++kind) game.Test(kind);
        game.End();
        std::putchar('\n');
    }
    return 0;
}
} // namespace weapontarget
