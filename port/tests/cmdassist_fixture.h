#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>

namespace cmdassist {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"assist check %d\n",line);std::abort(); }
}
inline void Show(U v) { std::printf("%x,",v); }
inline U Bits(float value) { U u;std::memcpy(&u,&value,4);return u; }
constexpr auto script=R"(
carrier={
 OnStopTransportLoading=function() end,
 OnTransportAborted=function() end,
 OnStopTransportUnloading=function() end
}
)";
constexpr U count=4,side=32;
struct Passenger {
    float x,y,z,tx,tz,speed,radius;
    U skip,states,sx,sz;
    bool flight;
};
struct Trial {
    U seed,n,loaded,step,gx,gz,w,h,layer;
    float speed,radius,x,z,targetX,targetZ;
    bool transport,flight;
    Passenger passengers[count];
    U Next() { seed=seed*1664525u+1013904223u;return seed>>8; }
    float Rate() {
        constexpr float speeds[]{0,.0009f,.001f,.002f,1,1.5f,2,3,5,12};
        return speeds[Next()%10];
    }
    explicit Trial(U i):seed(7919*i+61) {
        U mode=i%16;
        transport=mode!=15;
        n=mode==14?0:mode<10?count:1+Next()%count;
        loaded=n && (mode==6 || mode==7 || mode==8 || mode==11)?1+Next()%n:0;
        step=mode==7 || mode==8?2:mode==9?3:mode==10?4:mode==13?7:1;
        gx=2+Next()%22;gz=2+Next()%22;w=1+Next()%4;h=1+Next()%4;
        layer=Next()%2?1:8;
        speed=mode<9?float(10+Next()%15):Rate();
        radius=float(Next()%26);flight=Next()%2;
        x=Next()%34+.25f;z=Next()%29+.5f;
        targetX=(i%3?float(Next()%28):30000.f)+.75f;
        targetZ=(i%4?float(Next()%28):-29000.f)+.25f;
        for (U j=0;j<n;++j) {
            Passenger& a=passengers[j];
            a.x=Next()%32;a.y=Next()%5;a.z=Next()%31;
            a.tx=Next()%200;a.tz=Next()%128;a.radius=Next()%29;
            a.speed=mode<9?float(1+Next()%4):Rate();a.flight=Next()%2;
            a.skip=mode<2 || mode==5 || mode==7 || mode==6?0:Next()%13;
            a.sx=1+Next()%9;a.sz=1+Next()%7;
            a.states=mode==5?1u<<24:mode==6?1u<<8:0;
            if (a.skip==9) a.states|=1u<<8;
            if (a.skip==10) a.states|=1u<<24;
            if (a.skip==11 || mode==1) a.states|=1u<<25;
            if (mode==1) {
                a.x=i%32==1?0:8+5*j;a.y=a.z=0;a.tx=125;a.tz=0;
                radius=5;
            }
        }
    }
};
template<class World> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    auto w=std::make_unique<World>();
    for (U i=0;i<n;++i) {
        Trial t(i);
        std::printf("%u ",i);
        w->Start(t);
        w->Snapshot();
        if (t.transport) {
            w->Select(t);
            Show(w->Execute(0));
            w->Snapshot();
            Show(w->Execute(t.step));
            w->Snapshot();
            w->Child(t.step);
        } else Show(w->Execute(4));
        w->Drop();
        std::puts("");
    }
    return 0;
}
} // namespace cmdassist
