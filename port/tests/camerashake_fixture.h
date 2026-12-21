#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <algorithm>
namespace tremor {
using floats::Print;
using gpg::Vector3;
struct Event {
    Vector3 where;
    float radius,maximum,minimum,duration;
};

template<class State>
int Run(int argc,char** argv) {
    floats::Random rng{0x9b9980};
    for (int i=0,n=argc>1?std::atoi(argv[1]):1024;i<n;++i) {
        State state;
        auto x=[&] {return rng.Value()*.1f;};
        Event a{{x(),x(),x()},float(1+rng.Next()%150),float(1+rng.Next()%100)/16,
                float(rng.Next()%52)/16,float(1+rng.Next()%6)*.25f};
        Event b=a;
        b.where.x+=36;
        b.maximum=a.maximum*(i%3==0?.5f:i%3==1?1.f:1.5f);
        b.minimum*=.4f;
        b.duration=.5f;
        const Vector3 focus=i%4==0?a.where:i%4==1?a.where+Vector3{4,40,-6}:
                            i%4==2?a.where+Vector3{0,-4,10}:Vector3{x(),x(),x()};
        state.SetEnabled(i%7!=1);
        state.Start(a);
        for (int step=0;step<6;++step) {
            if (step==1) state.Start(b);
            if (step==2) state.SetEnabled(i%5!=0);
            if (step==4) state.Start(a);
            state.Advance(step==4?.016f:step==5?3.f:.125f);
            state.Read(focus);
        }
        state.End();
        std::putchar('\n');
    }
    return 0;
}
} // namespace tremor
