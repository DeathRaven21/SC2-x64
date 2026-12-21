#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace cmdpickup {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"pickup check %d\n",line);std::abort(); }
}
inline void Show(U v) { std::printf("%x,",v); }
inline U Bits(float value) { U u;std::memcpy(&u,&value,4);return u; }
constexpr auto script=R"(
result=''
carrier={}
cargo={
 OnAddToStorage=function(self,other) result=result..(other==carrier and 'S' or '?') end,
 OnStopTransportBeamUp=function(self) result=result..'C' end,
 OnMotionStateChange=function(self,to,from) result=result..to..from end,
 OnLayerChange=function(self,to,from) result=result..to..from end
}
)";
struct Trial {
    U id,flags,plan,kind,path;
    float range,distance;
    bool ferry,beam,loading,holding,assist,different,active,pending,unreachable;
    Trial(U i):id(i),flags((i*0x9e3779b9u)^(i>>8)),plan(i%12),kind(i%29),path((i/13)%8),
        range(float(int((flags>>18)%13)-4)),distance(float((i/9)%25)*.5f),
        ferry((flags&7)==1),beam(flags&8),loading((flags&48)!=0),holding((flags&0x1c0)==0x40),
        assist(flags&512),different(flags&1024),active(flags&2048),pending((flags&12288)!=0),
        unreachable((flags>>14&3)==2) {}
    U CargoState() const { return (ferry<<22)|(beam<<20)|2u; }
    U CarrierState() const { return (loading<<8)|(assist<<23); }
};
template<class Adapter>
int Run(int argc,char** argv) {
    Adapter a;
    int n=argc>1?std::atoi(argv[1]):4096;
    for (int i=0;i<n;++i) {
        Trial t(i);Show(i);
        a.Begin(t);
        if (a.Create(t.kind)) {
            a.Snapshot();
            for (int step=0;step<17;++step) {
                int result=a.Execute();
                Show(result);a.Snapshot();
                if (result==-1) break;
                if (result==10) {
                    if (t.plan<3 || step>=5) break;
                    a.Ready();
                }
                if (result==1 && a.Move() && t.plan<9) a.Approach(t.plan==0?5.f:0.f);
                if (step==0 && t.kind==8) a.KillCarrier();
                if (step==0 && t.kind==9) a.Stop();
                if (step==0 && t.kind==10) a.LoseMotion();
                if (t.plan==1) break;
            }
            a.Drop(t.plan==1);
        }
        a.End();
    }
    return 0;
}
} // namespace cmdpickup
