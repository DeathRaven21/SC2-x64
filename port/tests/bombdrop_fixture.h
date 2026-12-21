#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"

namespace bombdrop {
using Vec=gpg::Vector3;
using U=std::uint32_t;
using floats::Print;
template<class T> int Cases(int argc,char** argv) {
    int n=argc>1 ? std::atoi(argv[1]):8192;
    floats::Random rng{0x3e9774};
    auto value=[&] { return (int(rng.Next()%10001)-5000)*.01f; };
    T driver;
    for (int i=0;i<n;++i) {
        Vec start{value(),value(),value()},end{value(),value(),value()};
        Vec velocity{value(),value(),value()},gravity{0,-4.9f,0};
        if (i%3==0) gravity={value(),value(),value()};
        if (i%5==0) velocity.y=0;
        if (i%7==0) end.y=start.y;
        if (i%11==0) end=start;
        if (i%13==0) velocity={};
        if (i%17==0) gravity={};
        if (i%19==0) gravity={1.e-7f,0,0};
        if (i%23==0) {
            gravity={0,-2,0};
            start.y=0;end.y=4;velocity.y=i%2 ? -4.f:4.f;
        }
        driver.Check(start,velocity,end,gravity);
        std::putchar('\n');
    }
    return 0;
}
} // namespace bombdrop
