#pragma once
#include "flight_fixture.h"
#include "mapplacement_fixture.h"

namespace aircontact {
using namespace flight;
using Vec=gpg::Vector3;
struct Sample : Trial {
    placement::Sample map;
    U shape=i%11==0 ? 0:i%4==1 ? 2:1;
    Vec extent{1.5f+Random(1),.875f+Random(.8f),2.f+Random(1.75f)};
    Vec local{Random(.25f),Random(.5f),Random(.375f)};
    Vec center{Random(.75f),.75f+Random(.5f),Random(.625f)};
    Vec position{8+Random(7),2.25f+Random(4),8+Random(7)};
    Vec inertia{.5f+Random(.45f),.75f+Random(.7f),1+Random(.8f)};
    Vec spin{Random(6),Random(6),Random(6)};
    float mass=2+Random(1.8f);
    float clearance=i%5==0 ? 0:Random(.625f);
    float gap=i%13==0 ? 50:Random(3);
    bool inWater=(i/3)&1;
    explicit Sample(U i):Trial(i),map(i) {
        if (i%5==0) rotation={1,0,0,0};
        if (i%19==0) spin={};
        if (i%17==0) velocity={0,1,0};
        if (i%23==0) velocity={0,-2,0};
        if (i%31==0) {
            position.y=map.water;
            center=local={};
            rotation={1,0,0,0};
        }
    }
};
inline void Dump(Vec v) { Show(Bits(v.x));Show(Bits(v.y));Show(Bits(v.z)); }
template<class World> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):4096;
    World world;
    for (U i=0;i<n;++i) {
        Sample t(i);
        std::printf("%u ",i);
        world.Test(t);
        std::puts("");
    }
    return 0;
}
} // namespace aircontact