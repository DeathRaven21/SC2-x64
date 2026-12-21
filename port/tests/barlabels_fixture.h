#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <cstdlib>
#include <cstring>

namespace barlabels {
using floats::Print;
using U=std::uint32_t;
struct Sample {
    bool hide=false,custom=false,groups=false;
    U customColor=0,groupColor=0,groupCount=0;
    int fontSize=0;
    const char* face=nullptr;
    const char* primary=nullptr;
    const char* secondary=nullptr;
    float offset=0,extra=0;
    float anchor[2]{};
    gpg::Vector3 position{};
};
constexpr const char* keys[]{"1","Assault","Z"};
inline float Measure(const char* text) {
    std::printf("width[%s] ",text);
    return float(std::strlen(text))*6.375f;
}
inline void Draw(float x,float y,const char* text,U color) {
    std::printf("draw[%s] ",text);
    Print(x);Print(y);Print(color);
}
inline float Font(int size,const char* name) {
    std::printf("font[%d %s] ",size,name);
    return float(size)+.375f;
}

template<class Check> int Run(int argc,char** argv,Check check) {
    floats::Random rng{0x7ca38u};
    int n=argc>1 ? std::atoi(argv[1]) : 1024;
    auto val=[&]{return rng.Value()*.001f;};
    for (int i=0;i<n;++i) {
        Sample s;
        s.hide=i%13==3;
        s.custom=i%7!=6;
        s.groups=i%5!=4;
        s.customColor=rng.Next();s.groupColor=rng.Next();
        s.groupCount=(i/3)%4;
        s.fontSize=8+i%15;
        s.face=i%3?"Arial":"Times";
        s.primary=(i&1)?"Zebra":"";
        s.secondary=(i&2)?"Unit #2":"";
        s.offset=val()*1.5f;
        s.extra=val();
        s.anchor[0]=i%11==4 ? floats::FromBits(0x7fc00000) : 780*val();
        s.anchor[1]=i%9==2 ? floats::FromBits(0x7fc00000) : 540*val();
        s.position={val(),val(),val()};
        Print(U(i)); check(s); std::puts("");
    }
    return 0;
}
} // namespace barlabels
