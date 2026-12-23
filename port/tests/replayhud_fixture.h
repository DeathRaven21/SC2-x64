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
struct PauseCase {
    int n;
    bool Blocked() const { return n&1; }
    bool Play() const { return n&2; }
    bool Shortcut() const { return n&4; }
    int Depth() const { return (n>>3)%4; }
};
inline void PauseState(PauseCase c,bool selected,bool play,bool pause,int depth,bool held) {
    std::printf("toggle %d %d %d %d %d %d\n",c.n,selected,play,pause,depth,held);
}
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
        // Make the last active refresh distinct from the EOF inputs. A
        // 9-beat clip with a terminal fraction of 1 crosses a second.
        if (i&1) hud.Click(0,1);
        hud.Set(c.initial);
        if (!i) { c.tick=9; c.fraction=0; }
        hud.Update(c,false);
        hud.Set(c.initial<0?10:-10);
        if (!i) c.fraction=1;
        else c.tick+=600;
        hud.Update(c,true);
        hud.Click(1,0);
        hud.Click(1,1);
        if (i&1) hud.Click(0,1);
        std::puts("");
    }
    // An independent modal hold can outlive the replay button. The session
    // also supports a blocked pause request without disabling the button.
    for (int i=0;i<32;++i) hud.Toggle({i});
    for (int i=0;i<count;++i) hud.Life(i);
    return 0;
}
} // namespace replayhud
