#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace replayfiles {
using U=std::uint32_t;
inline void Check(bool pass,int line=__builtin_LINE()) {
    if (!pass) { std::fprintf(stderr,"replay files %d\n",line);std::abort(); }
}
struct Trial {
    U i;
    bool SignedIn() const { return i%5>1; }
    const char* Account() const { return "12345678901234567"; }
    const char* Profile() const { return i%7==0?Account():i%13==0?"local":"Local"; }
    const char* Suffix() const { return i%3==0?"SC2ReplayDLC":"SC2Replay"; }
    const char* Root() const { return i%4==0?"archive\\":"Synthetic replay collection\\"; }
    const char* Name() const { return i%7==1?"":"Battle report of the day"; }
    template<class Add> void Enumerate(Add add) const {
        const char* profiles[]{"Local","Other",Account()};
        const char* files[]{"A.SC2Replay","a.sc2replay","a.SC2ReplayDLC","another replay name.SC2Replay",
            "LastGame.sc2replay","lastgame.SC2Replay","a.backup","a","Multiple.dots.SC2Replay",
            "archive.SC2ReplayDLC","old\\New.SC2Replay",".SC2Replay","Trailing.","x.y.Z"};
        U seed=i*0x19660du;
        for (U k=0;k<i%39;++k) {
            seed=seed*1664525u+1013904223u;
            add(profiles[seed%3],files[(seed>>12)%14]);
        }
    }
};
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        Probe p(Trial{i});
        p.Refresh();
        for (bool profileOnly:{false,true}) std::printf(" [%s]",p.Path(profileOnly).c_str());
        std::puts("");
    }
    return 0;
}
} // namespace replayfiles
