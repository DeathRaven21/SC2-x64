#include "orig32.h"
#include "../cameraclock_fixture.h"

namespace camclock {
static std::int64_t __cdecl Counter() { static int tick=0;return ++tick; }
struct Original {
    U slots[2]{},session[0x480/4]{};
    Original() {
        U type=0;
        Call(0x9b9420,{0,P(&type)});
        Check(type==0x1393e08 && Call(0x9b9430,{0,P(&type)},{0})==P(&type));
        for (auto& s:slots) {
            s=~0u;
            Call(0x9bbf70,{0,P(&s)});
            Check(!s);
            Call(0x9c61f0,{0,P(&s)});
        }
    }
    void Set(int tick,float fraction,bool active) {
        for (U j=0;j<2;++j) {
            auto* value=reinterpret_cast<U*>(Call(0xefe00e,{},{4}));
            Call(j?0x9bbf90:0x9bbf80,{P(value)});
            Check(*value==(j?0x1394008:0x1393e14));
            Call(0x9c6200,{P(slots+j),0,P(value)});
            Check(slots[j]==P(value));
        }
        session[0x474/4]=U(tick);
        session[0x47c/4]=floats::Bits(fraction);
        *reinterpret_cast<U*>(0x18ca63c)=active ? P(session):0;
    }
    double Time(int clock) {
        U self=slots[clock],vt=*reinterpret_cast<U*>(self);
        return CallF(*reinterpret_cast<U*>(vt),{0,self});
    }
    ~Original() {
        *reinterpret_cast<U*>(0x18ca63c)=0;
        for (auto& s:slots) Call(0x9c61f0,{0,P(&s)});
    }
};
} // namespace camclock
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xb81330,reinterpret_cast<void*>(camclock::Counter));
    *reinterpret_cast<float*>(0x18ca78c)=.125f;
    *reinterpret_cast<std::int64_t*>(0x18ca790)=8;
    return camclock::Cases<camclock::Original>(argc,argv);
}
