#pragma once
#include "float_fixture.h"
#include "../include/gpg/Collision.h"
#include <cstdio>
#include <cstdlib>

namespace fxview {
using U=std::uint32_t;
using Vec=gpg::Vector3;
using floats::Bits;
inline void Emit(U v) { std::printf("%x,",v); }
inline float Value(U i) { return float(int(i*37%203)-101)*.25f; }
inline Vec Point(U i) { return {Value(i),Value(i*3+5),Value(i*31+17)}; }
inline bool Fog(U tick,Vec p,U requested) {
    Emit(requested);Emit(Bits(p.x));Emit(Bits(p.y));Emit(Bits(p.z));
    return requested==8 && p.x+p.z>Value(tick);
}
struct Frame {
    U tick,count;
    bool focus,attached,separate;
    Vec a[2],b[2],offset[2];
    float cutoff;
    Frame(U seed,U j)
        : tick(20*seed+j),count((seed+j/7)%3),focus(seed&2),attached(seed&4),separate(seed&8),
          a{Point(seed),Point(seed+j)},b{Point(3*seed),Point(17+seed-j)},
          offset{Point(seed*21+j),Point(seed*33-j)},cutoff(seed%4==0 ? 0:10) {}
    template<class Camera> void CameraAt(Camera& camera,U i) const {
        auto& f=camera.world;
        f.planes.resize(0,{});
        f.planes.resize(1,gpg::Plane{{1,0,0},i ? 20.f:Value(tick/5)});
        f.Rebuild();
        camera.scaled={.5f,-.25f,.75f,i ? -5.f:Value(tick/7)};
    }
};

template<class T> int Cases(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):256;
    for (U i=0;i<count;++i) {
        T rig;
        for (U j=0;j<20;++j) {
            Frame d(i,j);
            rig.Tick(d);
            std::puts("");
        }
    }
    return 0;
}
} // namespace fxview
