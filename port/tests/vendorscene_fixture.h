#pragma once
#include "float_fixture.h"
#include <string>

namespace vendorscene {
using U=std::uint32_t;
inline void Check(bool value) { if (!value) std::abort(); }
inline void Show(U kind,const char* name,bool flag,const char* argument) {
    std::printf(" %u:%s:%d:%s",kind,name ? name:"-",flag,argument ? argument:"-");
}
struct Trial {
    U i;
    std::string id;
    explicit Trial(U index):i(index) {
        constexpr U sizes[]{0,1,8,15,16,17,31,96};
        id.assign(sizes[i%8],char('A'+i%26));
    }
    unsigned Uses() const { return 1+(i/8)%5; }
    unsigned Reserve() const { return i%3==0 ? 14:i%3==1 ? 2:0; }
};
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Trial t(i);
        d.Open(t);
        for (U j=0;j<i%7;++j) {
            U count=2*t.Uses()+j;
            U where=j%3==0 ? count:j%3==1 ? 0 : count/2;
            d.Duplicate(where,(i+j*5)%count);
        }
        d.Publish(t);
        std::putchar('\n');
    }
    Driver::Finish();
    return 0;
}
} // namespace vendorscene
