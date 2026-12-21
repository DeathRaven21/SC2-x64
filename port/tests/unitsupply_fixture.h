#pragma once
#include "float_fixture.h"
#include <string>

namespace unitsupply {
using U=std::uint32_t;
constexpr auto init=R"(
brain,other,actor={},{},{}
local i=0
local args={0,-2,1,2.125,'-15.625','bad',true,0.5,0.1,1e12}
function sample()
    local u,m=actor,unit_methods
    local name=i%3==0 and '/UNITS/HEAVY_TANK_00' or 'LaNd'
    local can=m.CanBuild(u,name)
    assert(type(can)=='boolean')
    local function read() return m.GetFuelUseTime(u)..' '..m.GetFuelRatio(u) end
    result=tostring(can)..' '..read()
    assert(select('#',m.SetFuelUseTime(u,args[i%11+1]))==0)
    assert(select('#',m.SetFuelRatio(u,args[math.floor(i/11)%11+1]))==0)
    result=result..' '..read()
    i=i+1
end
)";
struct Trial {
    U ordinal,mask;
    float use,ratio;
    explicit Trial(U i) : ordinal((i*7919)%244),mask(i%8) {
        floats::Random random{0x7d4ba0+i};
        use=random.Value();
        ratio=random.Value();
    }
};
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) d.Play(Trial(i));
    return 0;
}
} // namespace unitsupply
