#pragma once
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <string>

namespace replayhud {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr const char* buttons[]={"ReplayPause","ReplayEnd","ReplaySpeedUp","ReplaySpeedDown"};
struct Case {
    int tick,initial,request;
    float fraction;
    explicit Case(int number) {
        U seed=unsigned(number)*1664525u+1013904223u;
        tick=number%9?(number%5?int(seed%900000):int(seed%600)*600):0;
        fraction=float(number%7)*.125f;
        initial=(number%21)-10;
        request=number%37-18;
    }
};
template<class T> int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):512;
    T hud;
    for (int i=0;i<count;++i) {
        Case c(i);
        std::printf("%u ",unsigned(i));
        hud.Set(c.initial);
        hud.Update(c,false);
        hud.Click(0,2);
        hud.Click(0,1);
        hud.Click(0,1);
        hud.Click(2,1);
        hud.Click(2,0);
        hud.Click(3,1);
        hud.Set(c.request);
        hud.Update(c,false);
        hud.Click(3,2);
        hud.ResetSpeed();
        hud.Update(c,false);
        hud.Update(c,true);
        hud.Click(1,0);
        hud.Click(1,1);
        std::puts("");
    }
    for (int i=0;i<count;++i) hud.Life(i);
    return 0;
}
} // namespace replayhud
