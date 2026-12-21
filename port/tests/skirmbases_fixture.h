#pragma once
#include "skirmres_fixture.h"
#include <string>

namespace skirmbases {
using skirmres::U;
using skirmres::Bits;
using skirmres::Value;
constexpr U limit=61;
constexpr const char* init=R"lua(
brain={} other={}
setmetatable(brain,{__index=moho.aibrain_methods})
function setup(i)
    local name=i%2==0 and 'one' or 'second-expansion-area'
    assert(brain:GetSkirmishBase('INITIAL')==nil)
    local a=brain:AddSkirmishBase('INITIAL',{10,3,30},i%19)
    local b=brain:AddSkirmishBase(name,{30,15,60},i%13+4)
    assert(type(a)=='table' and type(b)=='table' and a~=b)
    assert(brain:GetSkirmishBase('INITIAL')==a and brain:GetSkirmishBase(name)==b)
    assert(brain:GetSkirmishBase('initial')==nil)
    assert(brain:AddSkirmishBase(name,{7,8,9})==nil)
    result=tostring(getmetatable(a)==getmetatable(b))
end
)lua";
struct Trial {
    U i;
    U Count() const { return i%(limit+1); }
    U Period() const { return 1+i%11; }
    const char* Name() const { return i%2==0 ? "one":"second-expansion-area"; }
    int Priority(U index) const { return int((i*9+index*(1+i%5)+index*index)%13)-5; }
    bool Blocked(U index) const { return ((i^index)%7)==0; }
};
template<class Driver>
int Cases(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):128;
    for (U i=0;i<count;++i) {
        Driver d(Trial{i});
        d.Describe("INITIAL");
        d.Describe(d.t.Name());
        d.Work();
        std::puts("");
    }
    return 0;
}
} // namespace skirmbases
