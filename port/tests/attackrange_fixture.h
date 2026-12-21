#pragma once
#include "float_fixture.h"

namespace attackrange {
using U=std::uint32_t;
using floats::Print;
#define Check(ok) do { if (!(ok)) {std::fprintf(stderr,"attackrange %s:%d: %s\n",__FILE__,__LINE__,#ok);std::abort();} } while (false)
inline constexpr char setup[]=R"(
result=''
weapon={OnAssignedFocusEntity=function(self) result=self==weapon and 'focus' or 'bad' end}
)";
struct Sample {
    U bits,i,kind,count,mask,order;
    float x,y,z;
    bool Bit(U n) const { return ((bits>>n)&1)!=0; }
    Sample(U index,U random) : bits(random),i(index),kind(i%5),count((i/5)%4),
                               mask((i/20)%32),order(11+(random%4)) {
        constexpr float xs[]{1,2,3,4,5,6,7,8,2,2,1,3,4};
        x=xs[(i/3)%13];y=Bit(5)?2.f:0.f;z=Bit(6)?4.f:2.f;
    }
    float Max(U n) const { return n?5.f:3.f; }
    float Min(U n) const { return n?2.f:1.f; }
    float Track(U n) const { return float((i+n)%5)*.5f; }
    float Hover(U n) const { return n?6.f:2.f; }
    bool Building() const { return (i%11)==0; }
};
inline void Note(bool v) { std::putchar(v?'1':'0'); }
template<class T> int Cases(int argc,char** argv) {
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):4096;
    floats::Random rng{0x693c70};
    T test;
    for (U i=0;i<n;++i) {
        Sample s(i,rng.Next());
        test.Run(s);
        std::putchar('\n');
    }
    return 0;
}
} // namespace attackrange