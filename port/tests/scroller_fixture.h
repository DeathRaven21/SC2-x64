#pragma once
#include "aniresource_fixture.h"
#include <cstring>

namespace scrollers {
using anires::Check;
using anires::U;
inline U Count(U i) { return i*7%15; }

struct Record {
    U index=~0u;
    int axis=0,type=0;
    float value=0,interval=0,other=0,delay=0,offset=1,scale=1;
    int ticks=0;
    bool active=false;
    Record()=default;
    Record(U i,U j) {
        index=(i+j)%13;
        axis=int((i+2*j)%6);
        type=j==0 && i%4==3 ? 3 : int((i+3*j)%5);
        value=float(int(i+j)%14-7);
        interval=float(int(i+2*j)%33-9)/40;
        other=-value;
        delay=float(j)/20;
        offset=float(int(i*11+j)%37-13)/11;
        scale=float(int(i+j)%23-13)/7;
        ticks=int((i*3+j)%15)-2;
        active=(i+j)%2==0;
    }
    void Expect(const void* data) const { Check(!std::memcmp(data,this,41)); }
};
static_assert(sizeof(Record)==44);
struct Poses {
    float pose[2][7];
    explicit Poses(U i) {
        U rng=i+0x8adc20u;
        for (auto& p:pose) for (float& v:p) {
            rng=1664525u*rng+1013904223u;
            v=float(int((rng>>2)%1403)-701)/701.f;
        }
        if (i%11==0) std::memcpy(pose[1]+4,pose[0]+4,12);
        if (i%17==0) { pose[0][4]=0;pose[1][4]=-0.f; }
    }
};

inline void Trace(const void* data,U size) {
    auto* bytes=static_cast<const unsigned char*>(data);
    for (U i=0;i<size;++i) std::printf("%02x",unsigned(bytes[i]));
    std::puts("");
}

template<class Controller> void Exercise(Controller& c,U i) {
    if (i%5==0) c.Add(Record(i,0));
    if (i%7==0) c.Remove((i+2)%13);
    c.Setup(i,Poses(i));
    for (int tick=0;tick<5;++tick) {
        c.Step();
        c.State();
    }
}
} // namespace scrollers
