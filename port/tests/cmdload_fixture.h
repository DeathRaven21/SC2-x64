#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>

namespace cmdload {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"load check %d\n",line);std::abort(); }
}
inline void Show(U v) { std::printf("%x,",v); }
inline U Bits(float value) { U u;std::memcpy(&u,&value,4);return u; }
constexpr auto script=R"(
result=''
carrier={
 OnStartTransportLoading=function() result=result..'L' end,
 OnStopTransportLoading=function() result=result..'S' end,
 OnTransportAborted=function() result=result..'A' end
}
brain={ OnTransportFull=function() result=result..'F' end }
)";
constexpr U count=56,side=32;
struct Passenger {
    float x,y,z,size[4];
    int slots;
    U skip,wait;
};
struct Trial {
    U n,capacity,mode,end,seed;
    Passenger passengers[count];
    U Next() { seed=seed*1664525u+1013904223u;return seed>>8; }
    explicit Trial(U i):mode(i%7),end(i/7%6),seed(i*7919+293) {
        n=i%9==0?count:i%9==1?0:1+Next()%19;
        capacity=i%9==0?127:Next()%24;
        for (U j=0;j<n;++j) {
            auto& a=passengers[j];
            a.x=4.f+float(Next()%81)*.25f;
            a.y=float(int(Next()%9)-4)*.25f;
            a.z=4.f+float(Next()%81)*.25f;
            for (auto& x:a.size) x=float(Next()%5+1)*.25f;
            if (j%4==0) {
                for (auto& x:a.size) x=1;
                if (j%8==0) a.x=a.z=9.f;
            }
            a.slots=int(Next()%5);
            a.skip=n==count?0:Next()%14;
            a.wait=Next()%3;
        }
    }
    U State() const { return mode==1?1u<<21:mode==2?1u<<23:mode==3?1u<<4:0; }
    bool Teleport() const { return mode>=4; }
    bool Waiting() const { return mode==5; }
};
template<class World> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    auto w=std::make_unique<World>();
    for (U i=0;i<n;++i) {
        Trial t(i);
        std::printf("%u ",i);
        w->Start(t);
        w->Snapshot();
        for (U j=0;j<6;++j) {
            if (j==1) w->Sync(t.n);
            int step=w->Execute();Show(U(step));
            if (step==-1 || t.end==0) break;
            if (j==2 && t.end==1) break;
            if (j==3) w->Finish(t.end);
        }
        w->Snapshot();
        w->Drop(t);
    }
    return 0;
}
} // namespace cmdload
