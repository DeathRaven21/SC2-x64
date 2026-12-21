#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <limits>

namespace debugcollision {
using U=std::uint32_t;
using Vec=gpg::Vector3;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr U count=7;
struct Sample {
    U id,kind;
    Vec center,axis[3],extent,offset;
    explicit Sample(U k,U index)
        : id((index<<28)+k+1),kind((k+index)%3) {
        floats::Random r{k*31337+index*701+1};
        auto position=[&]() { return Vec{r.Value(),r.Value(),r.Value()}; };
        center=position();offset=position();
        if (k%6==1 || k%6==3) {
            axis[0]={.8f,.6f,0};axis[1]={-.6f,.8f,0};axis[2]={0,0,1};
        } else {
            axis[0]={0,0,-1};axis[1]={0,1,0};axis[2]={1,0,0};
        }
        extent=position()*.01f;
        if (k%5==0) extent.x=0;
        if ((k+2*index)%4==0) {
            float nan=std::numeric_limits<float>::quiet_NaN();
            if (k%3==0) center.x=nan;
            if (k%3==1) center.y=nan;
            if (k%3==2) center.z=nan;
        }
    }
};
template<class Line> void Print(const Line* lines,U n) {
    static_assert(sizeof(Line)==32);
    std::printf("%u ",n);
    for (U i=0;i<n;++i) floats::Print(lines[i]);
    std::puts("");
}
template<class Driver> int Run(int argc,char** argv) {
    Driver::Init();
    U n=argc>1 ? U(std::atoi(argv[1])):128;
    for (U k=0;k<n;++k) {
        Driver d(k);
        d.Draw();
    }
    Driver::Finish();
    return 0;
}
} // namespace debugcollision
