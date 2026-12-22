#pragma once
#include "float_fixture.h"
#include "camref_fixture.h"
#include "../include/gpg/Geometry.h"

namespace camscroll {
using camref::Check;
using camref::U;
using floats::Print;
using gpg::Vector3;
struct Trial {
    U n;
    float width,height,distance,strength,scale,pan,key,joy,rates[3],x,y;
    Vector3 side,forward,goal;
    bool Controller() const { return n&1; }
    bool Keyboard() const { return n&2; }
    bool NIS() const { return n%13==0; }
    bool MouseMode() const { return n&4; }
    bool Session() const { return n%7!=1; }
    bool Feedback() const { return n%5!=2; }
};
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):1024;
    Driver d;
    floats::Random random{0x9bac10};
    for (U i=0;i<n;++i) {
        auto sample=[&]{return float(int(random.Next()%4096)-2048)/1024;};
        Trial t{};
        t.n=i;
        t.width=i%2?640:1280;
        t.height=i%3?640:960;
        const float ranges[]{.125f,8,35.99f,36,36.001f,94,107.99f,108,108.01f,127,128,129,216,256,300,512};
        t.distance=ranges[i/2%16];
        t.strength=i%11?sample():0;
        t.scale=sample();
        t.pan=sample();t.key=sample();t.joy=sample();
        for (auto& v:t.rates) v=sample()*150;
        t.x=sample();t.y=sample();
        t.side={sample(),sample(),sample()};
        t.forward=i%17?Vector3{sample(),sample(),sample()}:Vector3{};
        t.goal={96+sample()*32,sample()*3,128+sample()*32};
        Print(i);
        d.Test(t);
        std::puts("");
    }
    return 0;
}
} // namespace camscroll