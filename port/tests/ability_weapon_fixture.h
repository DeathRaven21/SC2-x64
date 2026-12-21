#pragma once
#include "ability_modifiers_fixture.h"
#include "firetask_fixture.h"
namespace abilitywpn {
using modifiers::U;
using modifiers::Check;
using modifiers::Show;
inline constexpr const char* labels[]={"One","Other","Weapon ID longer than sixteen","4"};
inline constexpr const char* order[]={"One","Other","disabled","Weapon ID longer than sixteen","One","4"};
struct Sample {
    U count,mask,manual,toggle,enables,disables,remaining;
    explicit Sample(U i,floats::Random& r) {
        count=i%5;mask=r.Next();manual=r.Next();toggle=(i/5)%3;
        enables=r.Next()%7;disables=r.Next()%7;remaining=count?r.Next()%(count+1):0;
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):1024;
    floats::Random r{0x6b1df0};
    Driver d;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Sample s(i,r);
        d.Prepare(s);
        d.Capture();
        d.Change();
        d.State();
        d.Restore(s.remaining);
        d.State();
        std::puts("");
    }
    return 0;
}
} // namespace abilitywpn
