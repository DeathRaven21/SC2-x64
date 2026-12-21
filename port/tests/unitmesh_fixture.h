#pragma once
#include "anipose_fixture.h"

namespace unitmesh {
using namespace posetest;
inline const char* names[]={"joint_0","joint_5","joint_3","joint_15","joint_1","-2","unregistered"};
template<class Driver> void Trace(const std::string& path) {
    Driver d(path);
    floats::Random rng{trial+0x79f1c0};
    for (U pass=0;pass<4;++pass) {
        float scale=pass%3 ? rng.Value()/257.f:float(trial%3);
        d.Mesh(scale,Random(rng),pass==1 || (!pass && trial%2),pass!=1);
        d.Record();
        d.Pose(Random(rng),(trial+pass)%8);
        d.Record();
    }
    EmitStep();
}
} // namespace unitmesh
