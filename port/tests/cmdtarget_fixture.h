#pragma once
#include "float_fixture.h"
#include <array>

namespace cmdtarget {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U x) { std::printf("%x ",x); }
struct Vec { float x,y,z; };
struct Pose { float q[4]; Vec p; };
struct Target { U type,id; Vec pos; };
struct Data {
    U seed,flags,ordinal,count;
    float sizeY;
    Vec offset,blip;
    Pose current,pending;
    Target input;
    explicit Data(floats::Random& r,U i) {
        seed=r.Next(); flags=r.Next(); ordinal=r.Next()%160; count=r.Next()%4;
        auto value=[&]{ return float(int(r.Next()%8192)-4096)/16; };
        auto vec=[&]{ return Vec{value(),value(),value()}; };
        sizeY=value(); offset=vec(); blip=vec();
        current={{.5f,.5f,.5f,-.5f},vec()};
        pending={{-.5f,.5f,-.5f,.5f},vec()};
        if (i&1) {
            current.q[0]=.68f; current.q[1]=-.24f;
            current.q[2]=.48f; current.q[3]=.5f;
            pending.q[0]=.8f; pending.q[1]=.6f;
            pending.q[2]=pending.q[3]=0;
        }
        U tags[]={0,1,1,1,1,2,2,7};
        U ids[]={0,0x20,0x80000004,0xf0000042,0x80000006};
        input={tags[i%8],ids[i%8<5 ? i%8:0],vec()};
        if (i%8==6) input.pos={floats::FromBits(0x7f800101u),-0.f,floats::FromBits(0xff800000u)};
    }
};
constexpr U ids[]{0x20,0x80000004,0xf0000042};
inline const char* Name(U i) { return i==0?"-2":i==1?"Center":"unused"; }
template<class State> int Cases(int n) {
    State::Setup();
    floats::Random r{0x6574d0};
    for (int i=0;i<n;++i) {
        Data d(r,i);
        State s(d);
        s.CheckOrders();
        s.Targets(d);
        s.Finish();
        std::putchar('\n');
    }
    return 0;
}
} // namespace cmdtarget
