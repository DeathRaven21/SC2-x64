#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"

namespace picking {
using gpg::Vector3;
struct Pose { float w,x,y,z; Vector3 p; };
struct Sample {
    Pose current,previous;
    gpg::AxisAlignedBox mesh;
    Vector3 scale,size,offset;
    float rate,fraction;
    unsigned mode;
    bool blueprint;
};

template<class Check>
int Run(int argc,char** argv,Check check) {
    floats::Random random{0x6d922cfu};
    auto s=[&] { return random.Value()*.001f; };
    auto v=[&] { return Vector3{s(),s(),s()}; };
    auto pose=[&] { return Pose{s(),s(),s(),s(),v()*300}; };
    int count=argc>1?std::atoi(argv[1]):4096;
    for (int i=0;i<count;++i) {
        auto a=v(),b=v();
        for (int j=0;j<3;++j) if (a[j]>b[j]) { float t=a[j]; a[j]=b[j]; b[j]=t; }
        Sample t{pose(),pose(),{a,b},v()*5,v()*2,v(),s()*4,s()*3,unsigned(i)%10,(i&4)!=0};
        if (!(i%3)) t.rate=1;
        if (!(i%5)) t.fraction=.5f;
        if (!(i%7)) t.previous=t.current;
        if (!(i%11)) t.current={1,0,0,0,{}};
        if (!(i%13)) t.scale={1,1,1};
        if (!(i%17)) t.fraction=floats::FromBits(0x7fc00000);
        check(t);
        std::putchar('\n');
    }
    return 0;
}
} // namespace picking
