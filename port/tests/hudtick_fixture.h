#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace hudtick {
using U=unsigned;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"hudtick check failed at %d\n",line);
        std::abort();
    }
}
inline U Bits(float f) { U n;std::memcpy(&n,&f,4);return n; }
enum Step : U { Research,Top,Goals,Transmission,Reticle,Hover,Strategic,Movie,Commands,
                Scoreboard,Summary,Dialog,Chat,Replay,Toggle,CloseDialog,Resume,Gestures,
                CloseSave,InitOptions,CloseOptions };
inline void Note(U code) { std::printf(" %u",code); }
inline void Time(U code,float f) { std::printf(" %u.%x",code,Bits(f)); }
struct Trial {
    U n;
    bool Session() const { return n&1; }
    bool ResearchOpen() const { return n&2; }
    bool HasHover() const { return n&4; }
    bool HasMovie() const { return n&8; }
    bool HasCommands() const { return n&16; }
    bool IsReplay() const { return n&32; }
    bool Ended() const { return n&64; }
    bool Visible() const { return n&128; }
    bool Pending() const { return n%7!=0; }
    float Fade() const { return (n%11)*.125f; }
    float Duration() const { return (n%6)*.25f; }
    float Wait() const { return (int(n%15)-1)*.125f; }
    float Delta() const { return (int(n%13)-2)*.0625f; }
    bool DialogUp() const { return n&2; }
    bool MenuUp() const { return n&4; }
    bool SavesUp() const { return n&8; }
    bool OptionsUp() const { return n&16; }
    bool OptionsReady() const { return n&64; }
    bool OptionsVisible() const { return n&128; }
    bool CanDismiss() const { return Session() && (n&256); }
    bool Blocked() const { return n&512; }
    bool Controller() const { return n&1024; }
};
inline void Timers(bool pending,U elapsed,U fade,U opacity) {
    std::printf(" [%u:%x:%x:%x]",pending,elapsed,fade,opacity);
}
inline void State(bool focused,bool enabled,bool visible,bool active,bool allowed) {
    std::printf(" [%u%u%u%u%u]",focused,enabled,visible,active,allowed);
}
template<class Driver> int Cases(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):2048;
    for (int i=0;i<count;++i) {
        std::printf("%d",i);
        Driver driver{Trial{U(i)}};
        driver.Update();
        std::printf(" %u",driver.Blocked());
        driver.Clear();
        std::puts("");
    }
    return 0;
}
} // namespace hudtick
