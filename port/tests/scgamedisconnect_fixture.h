#pragma once
#include "scgameowner_fixture.h"

namespace scgamedisconnect {
using namespace scgameowner;
struct Trial {
    U i;
    bool Ranked() const { return i&1; }
    bool Lost() const { return i&2; }
    bool Summary() const { return i&4; }
    bool Driver() const { return i%5!=3; }
    int Focus() const { return int(i%3)-1; }
    bool Army() const { return i%7!=0; }
    bool Observer() const { return i&8; }
    bool Countdown() const { return i&16; }
    bool Prefs() const { return i%5!=1; }
    bool File() const { return i%7!=5; }
    bool Clear() const { return i%11==4; }
    bool Repeat(U step) const { return i&(32u<<step); }
    long long Elapsed() const {
        constexpr long long deltas[]{-10,0,1,10239,10240,10241,15360,1ll<<34};
        return deltas[i%8^(i/8)%8];
    }
};
inline long long Clock() { return ticks; }
inline std::string Label(const char* table,const char* key) {
    if (table) {
        Check(!std::strcmp(table,"multiplayer_general"));
        Check(!std::strcmp(key,"multiplayer_NetworkProblemOthers"));
        std::printf(" problem");
        return "Issue with other players";
    }
    Check(!std::strcmp(key,"dialog_ok"));
    std::printf(" ok");
    return "OK";
}
inline void Prompt(const char* text,const char* label,bool waiting,bool pause) {
    Show(text,waiting,pause);
    std::printf("(%s)",label);
}
inline void Eject() { std::printf(" eject"); }
inline void Summary() { std::printf(" summary"); }
inline void Stop() { std::printf(" stop"); }
inline void Quit() { std::printf(" quit"); }
inline void Voice() { std::printf(" voice"); }
inline void Save() { std::printf(" save"); }
inline void Followup() { std::printf(" followup"); }
inline void Flags(bool shown,bool dismissed,long long last) {
    std::printf(" %u%u.%lld",U(shown),U(dismissed),last);
}
inline void Result(bool pending,U value,U rounds,U unitCap,bool empty) {
    std::printf(" %u.%u.%u.%u.%u",U(pending),value,rounds,unitCap,U(empty));
}
template<class Test> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Test test;
    for (U i=0;i<n;++i) {
        visible=false;
        ticks=(1ll<<36)+i;
        std::printf("%u",i);
        test.Step(Trial{i});
        std::putchar('\n');
    }
    return 0;
}
} // namespace scgamedisconnect
