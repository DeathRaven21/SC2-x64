#pragma once
#include "userpick_fixture.h"

namespace navpick {
using namespace picktest;
inline void Verify(bool ok) { if (!ok) std::abort(); }
inline void Toggle(const char* token) { std::printf(" %s",token); }
struct Input {
    U i;
    bool Agent(U k) const { return i%7!=1 && (i+k)%5; }
    bool Select(U k) const { return ((i+7)>>k)&1; }
    bool Exists(U k) const { return k!=(i%8); }
    bool Valid() const { return i%5!=0; }
    bool Active() const { return i%19!=3; }
    bool Resurrectable() const { return i&32; }
    static constexpr U Marker(U k) { return 0x20+2*k; }
    Case Scene() const {
        Case c;
        c.distance=i%3==0?150.f:i%3==1?151.f:70.f;
        c.perspective=i&1;
        c.items[0].p={64,8,65};
        c.items[1].p={64.75f,9,65.5f};
        c.items[2].p={63,8,65.25f};
        c.items[3].p={64,8,66};
        c.items[1].dead=i%4==0;
        c.items[0].flag=i%6==1;
        if (i%13==4) c.items[1].p=c.items[0].p;
        for (U j=0;j<4;++j) {
            auto& t=c.items[j];
            t.visual=(i+j)%4!=0;
            t.scale=.5f+float((i*13+j*3)%18)*.0625f;
            if ((i+j)%7==3) { t.w=.9238795f; t.y=.38268343f; }
        }
        return c;
    }
};
template<class Runner> int Run(int n) {
    for (U i=0;i<U(n);++i) {
        Input in{i};
        Case scene=in.Scene();
        std::printf("%u",i);
        Runner test(in,scene);
        for (U k=0;k<4;++k) {
            test.Invoke(scene.items[k].p,0,in.Valid(),in.Active());
            test.Invoke(scene.items[k].p,6,true,true);
        }
        test.Invoke(scene.items[1].p,150,false,true);
        test.Invoke(scene.items[3].p,1,true,true);
        std::puts("");
    }
    return 0;
}
} // namespace navpick
