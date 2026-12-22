#pragma once
#include "float_fixture.h"
#include <string>

namespace buildtemplate {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Point { float x,y,z; };
struct Entry { Point p; U id; std::string name; };
inline Entry Item(U n,U i) {
    auto name="ub"+std::to_string(n+i);
    if ((i+n)%3==0) name+="_long_blueprint_identifier";
    if ((i+n)%11==0) name.clear();
    return {{float(i)-12.5f,float(n)*.125f,-float(i*i)*.25f},n^i,name};
}
inline void Row(Point p,U id,const char* name) {
    floats::Print(p);
    std::printf("%u %s\n",id,name);
}
inline void Summary(U count,U cap,bool local,float w,float h) {
    std::printf("%u %u %d %x %x\n",count,cap,local,floats::Bits(w),floats::Bits(h));
}
template<class T> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    floats::Random rng{0x81c731d};
    for (U i=0;i<n;++i) {
        U count=i%51;
        T test;
        test.Init(i,count,rng.Value(),rng.Value());
        test.Copy();
        test.Clear();
        test.Show();
        test.Release(i%3);
    }
    return 0;
}
} // namespace buildtemplate
