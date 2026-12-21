#pragma once
#include "float_fixture.h"
#include <cmath>

namespace aimmath {
using namespace floats;
using U=std::uint32_t;

template<class Pose,class Vec,class Mat,class Test>
int Run(int argc,char** argv,Test test) {
    Random rng{0x708100};
    auto sample=[&] { return rng.Value()*.15f; };
    auto vector=[&] { return Vec{sample(),sample(),sample()}; };
    auto component=[&] { return float(int(rng.Next()%2049)-1024)*.001f; };
    U count=argc>1 ? U(std::atoi(argv[1])):8192;
    for (U i=0;i<count;++i) {
        Pose muzzle{{component(),component(),component(),component()},vector()};
        auto target=vector(),velocity=vector();
        velocity={velocity.x*.08f,velocity.y*.08f,velocity.z*.08f};
        Mat m{{vector(),vector(),vector()}};
        m.row[1].z=component();
        float speed=sample(),gravity=-4.9f;
        if (i%3) speed=std::abs(speed);
        switch (i%40) {
        case 0: m.row[1].z=-1; break;
        case 1: m.row[1].z=1; break;
        case 2: m.row[1].z=0; break;
        case 3: m.row[1].z=-0.f; break;
        case 4: velocity={}; break;
        case 5: velocity={.001f,0,0}; break;
        case 6: velocity={.0009f,0,0}; break;
        case 7: velocity={speed,0,0}; break;
        case 8: velocity={0,.001f,.01f}; speed=.01f; break;
        case 9: target=muzzle.position; break;
        case 10: target=muzzle.position; target.y+=10; break;
        case 11: target=muzzle.position; target.z+=.002f; break;
        case 12: gravity=0; break;
        case 13: gravity=.25f; break;
        case 14: speed=0; break;
        case 15: muzzle.rotation={1,0,0,0}; speed=.001f; break;
        case 16: muzzle.rotation={.70710677f,.70710677f,0,0}; break;
        case 17: muzzle.rotation={}; break;
        case 18: speed=3000; break;
        case 19: target={0,0,0}; muzzle.position={}; velocity={}; speed=0; break;
        case 20: target={100,0,0}; muzzle.position={}; gravity=-1; speed=10; break;
        case 21: m.row[1].z=FromBits(0x3f7fffff); break;
        case 22: m.row[1].z=FromBits(0xbf7fffff); break;
        }
        test(i,muzzle,target,velocity,m,speed,gravity,sample());
        std::putchar('\n');
    }
    return 0;
}
} // namespace aimmath
