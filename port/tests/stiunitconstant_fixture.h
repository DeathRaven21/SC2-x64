#pragma once
#include "stiunitinfo_fixture.h"
#include <limits>

namespace unitconstant {
using anires::Check;
using anires::U;

struct Input {
    bool blueprint;
    int number,command,toggle,fire;
    std::array<float,29> values;
    std::array<float,3> constant;
    bool flags[3];
    explicit Input(U i) {
        floats::Random r{i+0x6178e0};
        blueprint=bool(i&1);
        number=int(r.Next());
        command=int(r.Next());
        toggle=int(r.Next());
        fire=int(i%4)-1;
        for (auto& f:values) f=r.Finite();
        for (auto& f:constant) f=r.Finite();
        if (i%6==1) values[i%29]=floats::FromBits(0x7fa01021);
        if (i%6==2) values[i%29]=-0.0f;
        flags[0]=bool(i&2);
        flags[1]=bool(i&4);
        flags[2]=bool(i&8);
    }
};
inline void CheckDefaults(const std::array<float,29>& f) {
    const std::array<float,29> defaults={{
        1,std::numeric_limits<float>::infinity(),1,1,1,1,1,1,1,0,0,0,0,0,1,1,1,10,5,0,10,1,1,1,0,1,1,0,0
    }};
    Check(f==defaults);
}
inline void Verify(U i,bool bp,const std::array<float,29>& values,int number,int command,
                   int toggle,int fire,bool x,bool y,bool z) {
    Input s(i);
    for (U j=0;j<29;++j) {
        auto bits=floats::Bits(s.values[j]);
        Check(floats::Bits(values[j])==(bits==0x7fa01021 ? 0x7fe01021:bits));
    }
    Check(s.blueprint==bp && s.number==number && s.command==command && s.toggle==toggle && s.fire==fire);
    Check(x==s.flags[0] && y==s.flags[1] && z==s.flags[2]);
}
inline void Verify(U i,const std::array<float,3>& f,bool x,bool y,bool z) {
    Input s(i);
    Check(s.constant==f && x==s.flags[0] && y==s.flags[1] && z==s.flags[2]);
}
inline U StatsId(U i) { return (i%5==2) ? 0:(i%3+1); }
inline int ExpectedValue(U id) { return int(id)*-759; }
} // namespace unitconstant
