#pragma once
#include "anipose_fixture.h"
#include <limits>

namespace entitypose {
using namespace posetest;
struct Sample {
    Transform world,offset;
    float scale[3],height,center[3];
    explicit Sample(floats::Random& r) : world(Random(r)),offset(Random(r)) {
        for (auto& v:scale) v=r.Value()/300;
        height=r.Value()/4;
        for (auto& v:center) v=r.Value();
    }
};
template<class Driver> void Compare(const std::string& name) {
    floats::Random rng{0x760320u+trial};
    Sample s(rng);
    Driver d(name,s);
    int n=int(Get(file.data()+44));
    for (int i=-2;i<=n;++i) d.Query(i,n);
    // Include the exact water line, an unordered height, a dry map, mixed
    // bone heights and the fallback when no named target bones are present.
    U seed=0x79e640u+trial;
    d.Water(seed++,s.world.data[5],true,false,false);
    d.Water(seed++,s.world.data[5],true,true,false);
    d.Water(seed++,0,false,true,false);
    d.Water(seed++,std::numeric_limits<float>::quiet_NaN(),true,false,false);
    d.Limit(n/2);
    d.Water(seed++,s.offset.data[5],true,true,false);
    d.Water(seed++,s.world.data[5],true,true,true);
    d.Water(seed++,s.world.data[5]+8,true,false,true);
    d.Water(seed++,s.world.data[5]-8,true,true,true);
    for (int i=n-1;i>=0;--i) d.Query(i,n);
    EmitStep();
}
} // namespace entitypose
