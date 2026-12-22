#pragma once
#include "float_fixture.h"

namespace uicoordinates {
using U=unsigned;
struct Pair { float x,y; };
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Trial {
    U head,width,height;
    Pair point,size;
    U calls=0;
    U Width(U id) {
        Check(id==head && calls%2==0);
        ++calls;
        return width;
    }
    U Height(U id) {
        Check(id==head && calls%2==1);
        ++calls;
        return height;
    }
    Trial(U n,floats::Random& random) {
        static constexpr U common[]{0,1,2,256,640,768,1024,1920,1080,3840,2160,16777217,~0u,0x80000000u};
        static constexpr U bits[]{0,0x80000000u,0x3f800000,0x7f800000,0xff800000u,0x7fa12345,0x7fc34567,1,~0u};
        head=n%2;
        width=n%3 ? common[(n/2)%14]:random.Next();
        height=n%5 ? common[(n/3)%14]:random.Next();
        auto value=[&](U k) {
            U m=n*23+k*7;
            return m%4==0?floats::FromBits(bits[(m/4)%9]):floats::FromBits(random.Next());
        };
        point={value(0),value(1)};
        size={value(2),value(3)};
    }
    void Print(Pair pixels,Pair units,Pair divided) {
        Check(calls==4);
        floats::Print(pixels);
        floats::Print(units);
        floats::Print(divided);
        std::puts("");
    }
};
template<class Probe> int Run(int argc,char** argv) {
    Probe d;
    U n=argc>1?std::atoi(argv[1]):2048;
    floats::Random random{0x133fd3cu};
    for (U i=0;i<n;++i) {
        Trial t(i,random);
        d.Test(t);
    }
    return 0;
}
} // namespace uicoordinates
