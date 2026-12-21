#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <string>

namespace weaponfire {
using U=std::uint32_t;
using V=gpg::Vector3;
using floats::Print;
inline constexpr const char* setup=R"(
result=''
weapon={
  OnGotTarget=function(self) if self==weapon then result=result..'G' end end,
  OnFire=function(self) if self==weapon then result=result..'F' end end
}
)";
struct Sample {
    V source,dest;
    float range;
    bool notify,stats,blocked,knockback;
    const char* name;
};
template<class T> int Cases(int argc,char** argv) {
    int n=argc>1 ? std::atoi(argv[1]):1024;
    T test;
    floats::Random random{0x1837da};
    const char* labels[]={"x","TANK_TEST","alpha","test long ID 03 heavy artillery"};
    for (int i=0;i<n;++i) {
        U a=random.Next();
        Sample s{{random.Value(),random.Value(),random.Value()},
                 {random.Value(),random.Value(),random.Value()},
                 float(a%101),bool(a&1),bool(a&2),i%7==0,i%11==0,labels[i%4]};
        test.Shoot(s);
        for (auto* tail:{"Fired","MaxFireRange","TotalFireRange","AvgFireRange"})
            test.Stats((std::string("RealTimeStats_")+s.name+"_Shots_"+tail).c_str());
        test.Events();
        std::putchar('\n');
    }
    return 0;
}
} // namespace weaponfire
