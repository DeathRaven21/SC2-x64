#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>

namespace cmdferry {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"ferry check %d\n",line);std::abort(); }
}
inline void Show(U v) { std::printf("%x,",v); }
inline U Bits(float value) { U u;std::memcpy(&u,&value,4);return u; }
constexpr auto script=R"(
events=''
carrier={
 OnFerryPointSet=function() events=events..'F' end,
 OnStopTransportLoading=function() end,
 OnTransportAborted=function() end,
 OnStopTransportUnloading=function() end
}
)";
constexpr U count=4,side=32;
enum Mode : U {
    Direct,Production,Chain,Escort,Signal,NoCarrier,Unrelated,NoPoint,Spawn,Missing,
    LeaderBusy,Expired,NumModes
};
struct Trial {
    U seed;
    Mode mode;
    explicit Trial(U i):seed(i/NumModes),mode(Mode(i%NumModes)) {}
    bool DirectOrder() const { return mode==Direct || mode==NoPoint || mode==Spawn || mode==Missing; }
    bool Factory() const { return mode==Production || mode==Chain || mode==LeaderBusy; }
    bool Following() const { return mode==Chain || mode==Escort || mode==LeaderBusy || mode==Expired; }
    bool SignalOrder() const { return mode==Signal || mode==NoCarrier; }
    U Guard() const { return mode==Production?1:SignalOrder()?2:3; }
    U Filter(U j) const {
        if (seed%8==1) return 4;
        if (seed%7==0 || !j) return seed%5==0?0:15;
        return (seed*13+j*7)%16;
    }
    bool Commander(U j) const { return j==2 || (seed%8==3 && !j); }
    bool CarriesCommander() const { return seed%3==1; }
    U State(U j) const {
        auto skip=Filter(j);
        return (skip==4?0:0x400000)|(skip==6?128:0)|(skip==7?0x4000:0);
    }
    U Target(U j) const { auto s=Filter(j);return s==10?0:s==11?3:Factory()?1:2; }
    bool Loaded() const { return seed%4!=2; }
    U RouteSize() const { return 1+seed%4; }
    U Index() const { return (seed/2)%6; }
    U Step() const { return (seed/3)%6; }
    bool Pending(U j) const { return j==1 && seed%3==1; }
    bool LeaderMoving() const { return mode==LeaderBusy; }
    bool Match() const { return mode==Signal && seed%7!=4; }
    bool StartFar() const { return seed%4==1; }
    bool Lost() const { return seed%11==7; }
    bool Null(U j) const { return j && j==1+seed%3 && seed%5==2; }
    U OrderType(U j) const { return (seed%5==4 && j==2)?1:Factory()?2:19; }
    float X(U j) const { return 7.5f+2*j+float(seed%5)*.25f; }
    float Z(U j) const { return 11.25f+j+float(seed%9)*.25f; }
    float Radius() const { return seed%3==0?5.f:seed%3==1?0.f:1.f; }
    U Flags() const { return seed%2?2:0; }
};

template<class World> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    auto w=std::make_unique<World>();
    for (U i=0;i<n;++i) {
        Trial t(i);
        std::printf("%u ",i);
        w->Start(t);
        w->Snapshot();
        w->Select(t);
        // Let the parent advance naturally, completing each child before the next beat.
        if (t.seed%8==1) for (U j=0;j<12;++j) {
            auto phase=w->Phase();
            auto delay=w->Beat();
            Show(delay);
            w->Snapshot();
            w->Child(phase);
            if (delay==-1) break;
        }
        for (U step:{t.Step(),0u,1u,2u,3u,4u,9u}) {
            Show(w->Execute(step,t.Index()));
            w->Snapshot();
            w->Child(step);
        }
        w->Drop(t.seed%2!=0);
        std::puts("");
    }
    return 0;
}
} // namespace cmdferry
