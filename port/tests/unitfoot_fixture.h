#pragma once
#include "buildcheck_fixture.h"
#include <vector>

namespace unitfoot {
using namespace placement;
struct Case : buildcheck::Board {
    Vector3 pos;
    std::vector<float> rects;
    std::vector<std::uint8_t> stamp;
    bool marked,alt;
    explicit Case(U n) : Board(n) {
        pos={6.f+float(n%17)*.25f,.1f,6.f+float(n%5)*.5f};
        unsigned size=2+n%4;
        primary={std::uint8_t(size),std::uint8_t(2+(n/4)%4),std::uint8_t(n%16),0,0,0,0};
        alternate={3,3,0,0,0,0,0};
        alt=n&16;marked=n%11!=3;
        mobile=n%7==1;
        if (n%4) rects={1.5f,-1.f,.875f,.5f};
        if (n%4==2) rects.insert(rects.end(),{-1.5f,1.5f,.75f,1.f,2.f,2.75f,1.25f,.5f});
        if (n%13==3) rects.resize(2);
        if (n%5==0) {
            stamp.resize(64);
            for (auto& b:stamp) b=std::uint8_t(Next()%256);
        }
    }
    void Masks(U count,U flags,bool dirty) const {
        Word(count);Word(flags);Word(dirty);
        U hash=0;
        for (auto& layer:costs) for (auto c:layer) hash=hash*16777619u^c;
        Word(hash);
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1 ? std::atoi(argv[1]):512;
    Driver d;
    for (U i=0;i<n;++i) {
        Case c(i);
        d.Begin(c);
        d.Add(c);
        d.CheckState(c);
        d.Add(c);
        d.CheckState(c);
        d.Remove();
        d.CheckState(c);
        d.Remove();
        d.CheckState(c);
        std::puts("");
    }
    return 0;
}
} // namespace unitfoot
