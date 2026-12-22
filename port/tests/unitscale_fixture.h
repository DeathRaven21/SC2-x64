#pragma once
#include "scm_fixture.h"
#include <cstdio>

namespace unitscale {
using scmtest::Check;
using scmtest::U;
using floats::Bits;
constexpr const char* names[]={"SetUnitScaleMod","IncUnitScale","DecUnitScale"};
constexpr char setup[]="function LOC(s) return 'user '..s end";
inline void Message(const char* s) { std::printf(" [%s]",s); }
inline void Axes(U x,U y,U z) { std::printf(" %08x/%08x/%08x",x,y,z); }
inline void Actor(U scale,U count,bool shared,bool model,U refs) {
    std::printf(" pose%08x/%u/%d/%d/%u",scale,count,shared,model,refs);
}
struct Plan {
    U i;
    bool Connected() const { return i%13!=1; }
    U Count() const { return i%7 ? 1+i%2 : 0; }
    U Id(U j) const { return 17+2*i+j; }
    const char* Name(U j) const { return j?"test_unit_2":"long_unit_blueprint_name"; }
    float Scale(U j) const { return (int((17*i+13*j)%57)-16)*.125f; }
    const char* Value() const {
        const char* val[]={nullptr,"5.75","-.125","20garbage","not a number","-0.000000000000000012375"};
        return val[i%6];
    }
};
template<class Host> int Compare(int n) {
    Host::Start();
    for (U i=0;i<U(n);++i) {
        scmtest::trial=i;
        scmtest::Generate(11*i+7);
        std::printf("%u",i);
        Host h{Plan{i}};
        const char* options[]={"ren_ScaleStep .01","ren_ScaleStep -0.125",
            "ren_ScaleStep 0","ren_ScaleStep 12"};
        h.Step(options[i%4]);
        h.Execute(0,Plan{i}.Value());
        h.Execute(1,"123");
        h.Execute(2,nullptr);
        std::puts("");
    }
    Host::Finish();
    return 0;
}
} // namespace unitscale
