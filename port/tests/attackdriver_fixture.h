#pragma once
#include "float_fixture.h"
#include <algorithm>

namespace attackdriver {
using U=std::uint32_t;
using floats::Print;
#define Check(ok) do { if (!(ok)) {std::fprintf(stderr,"attackdriver %s:%d: %s\n",__FILE__,__LINE__,#ok);std::abort();} } while (false)
inline constexpr char setup[]=R"(
result=''
weapon={OnGotTarget=function(self) result=result..(self==weapon and 'G' or '!') end}
)";
struct Point { float x,y,z; };
struct Sample {
    U n,flags,kind,retry,armyFlags,queue,order;
    Point guard{},escort{},target{};
    bool Bit(U i) const { return (flags>>i)&1; }
    bool Track() const { return n%17!=0; }
    bool Attack() const { return n%4==1; }
    bool Live() const { return kind==3; }
    Sample(U index,U random) : n(index),flags(random),kind(index%7),
          retry((index/7)%5),armyFlags((random>>6)&63),queue((index/19)%3),
          order(21+(index/31)%3) {
        constexpr Point points[]{{},{-0.f,0,0},{1,0,1},{3,0,3},{10,0,5},{5,1,0},{2,0,7}};
        guard=points[(index/7)%7];escort=points[(index/49)%7];
        target={float(1+random%11),0,2};
    }
};
template<class T> int Cases(int argc,char** argv) {
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):4096;
    floats::Random rng{0x696290};
    {
        T test;
        for (U i=0;i<n;++i) {
            Sample s(i,rng.Next());
            test.Prepare(s);
            for (int k=0;k<3;++k) test.Tick();
            std::putchar('\n');
        }
        test.Digest();
    }
    T::Finish();
    return 0;
}
} // namespace attackdriver