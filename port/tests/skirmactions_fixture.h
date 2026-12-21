#pragma once
#include "skirmres_fixture.h"
#include <string>

namespace skirmactions {
using skirmres::U;
using skirmres::Value;
using skirmres::Bits;
constexpr U count=5;
constexpr const char* init=R"lua(
brain={} result=""
function brain:AiSkirmishResearchNeed(v)
    assert(self==brain)
    result=result.."/"..tostring(v)
end
function setup(i)
    response=({{"Defense",i/16,"ENERGY","Percent"},
               {"LandUnits",i/16,"MASS","Cap"},
               {"ESKIRMISHRES_Defense",i/16,"ECON_MASS","Unknown"}})[i%3+1]
    flag={i%2==1 and "flag" or "a-longer-flag-for-an-expansion"}
    research=({{}, {"first", "second", 17}, {false, "third", true}})[i%3+1]
end
)lua";
struct Trial {
    U i;
    bool Dead(U j) const { return (i+3*j)%11==0; }
    U Ordinal(U j) const { return (i+j)%5==0 ? 36:37; }
    bool Queue(U j) const { return (i+7*j)%13!=0; }
    bool Enabled(U j) const { return (i+4*j)%7!=1; }
    const char* Ability(U j) const { return (i+3*j)%8==3 ? "other":"halfbake"; }
    bool Cooldown(U j) const { return (i+6*j)%9==4; }
    U State(U j) const { return (i+j)%4; }
    const char* Flag() const { return i%2 ? "flag":"a-longer-flag-for-an-expansion"; }
};
template<class Driver>
int Cases(int argc,char** argv) {
    U n=argc>1 ? std::atoi(argv[1]):256;
    for (U i=0;i<n;++i) {
        Driver d(Trial{i});
        d.Apply(0,"response");
        d.Apply(2,"flag");
        d.Apply(2,"flag");
        d.Apply(5,"research");
        d.Apply(4,nullptr);
        d.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace skirmactions
