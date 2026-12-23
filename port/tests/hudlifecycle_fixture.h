#pragma once
#include <cstdio>
#include <cstdlib>

namespace hudlifecycle {
using U=unsigned;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"HUD lifecycle check failed at %d\n",line);
        std::abort();
    }
}
enum Panel : U {
    Strategic,Construction,Selection,Top,Research,Hover,Commands,Groups,Tip,Transmission,
    Objectives,Reticle,Scoreboard,Idle,Menu,Movie,Campaign,Chat,Options,Saves,Challenge,
    ReplayMenu,Replay,Dialog,Summary,Custom,Count
};
struct Trial {
    U n;
    bool Controller() const { return n&1; }
    bool ResearchOnly() const { return n&2; }
    bool Loaded() const { return n&4; }
    bool Session() const { return n&8; }
    bool HasArmy() const { return n&16; }
    int Focus() const { return n&32?-1:int(n/64%4); }
    U Color() const { return n*10397623u+0xff107030u; }
};
inline void Notify(char code,U panel) { std::printf(" %c%u",code,panel); }
inline void Input(U disabled) { std::printf(" input%u",disabled); }
inline void State(bool focused,bool subscribed,bool layer,bool collect,bool loading,
                  bool tooltips,U color) {
    std::printf(" [%u%u%u%u%u%u:%x]",focused,subscribed,layer,collect,loading,tooltips,color);
}
template<class Driver> int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<count;++i) {
        std::printf("%d",i);
        Trial t{U(i)};
        Driver driver{t};
        if (t.ResearchOnly()) driver.Research();
        else {
            driver.Initialize();
            driver.Inspect();
            driver.Activate();
        }
        driver.Inspect();
        driver.Refresh();
        driver.Shutdown();
        driver.Inspect();
        driver.Refresh();
        std::puts("");
    }
    return 0;
}
} // namespace hudlifecycle
