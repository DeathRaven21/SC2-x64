#pragma once
#include "simcommand_fixture.h"

namespace recheck {
using simcon::U;
using simcon::Number;
using simcon::Check;
constexpr U count=10,nblue=8;
struct Trial {
    U next[nblue]{},seed[nblue]{},allowed,blocked,masks[nblue]{},types[count]{},bp[count]{};
    bool cancel;
    Trial(U i) : cancel(i%2) {
        floats::Random r{0x7fb390u+i};
        allowed=i%7?r.Next():~0u;
        blocked=i%5?r.Next()&r.Next():0;
        for (auto& m:masks) m=r.Next();
        next[0]=1;next[1]=2;next[2]=i%3 ? 3 : 7;
        seed[1]=i%6==0 ? 7 : 0;
        seed[2]=i%4==0 ? 1 : i%4==1 ? 6 : 0;
        seed[3]=i%3==0 ? 2 : 0;
        constexpr U codes[]={2,9,10,29,9,10};
        for (U j=0;j<count;++j) {
            types[j]=codes[r.Next()%6];bp[j]=r.Next()%nblue;
        }
        for (U n=1;n<=3;++n) {
            U j=(n-1)*3;
            types[j]=29;bp[j]=n;types[j+1]=9;types[j+2]=10;
        }
    }
};
inline std::string Name(U i,bool upper=false) {
    return std::string(upper?"PREFIX":"prefix")+char('0'+i);
}
template<class Driver> int Cases(U n) {
    Driver::Init();
    for (U i=0;i<n;++i) {
        Trial t(i);
        Driver driver(t);
        driver.Run(t);
        std::puts("");
    }
    return 0;
}
} // namespace recheck
