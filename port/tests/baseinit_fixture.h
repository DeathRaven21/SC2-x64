#pragma once
#include "skirmres_fixture.h"
#include <string>

namespace baseinit {
using skirmres::U;
using skirmres::Bits;
using skirmres::Value;
constexpr const char* init=R"lua(
brain={} other={} troop={}
setmetatable(brain,{__index=moho.aibrain_methods})
function configure(n)
    local base=brain:AddSkirmishBase('INITIAL',{n,3.25,20},12)
    local v=base:GetPosition()
    assert(v[1]==n and v[2]==3.25 and v[3]==20)
    function childPosition()
        local other=base:GetPosition()
        assert(other[1]==n and other[2]==3.25 and other[3]==20)
    end
    assert(moho.skirmish_base_manager_methods.AddUnit==base.AddUnit)
    assert(not base:AddUnit(troop))
    base:UseSkirmishBaseBlueprint('no-matching-template',n%2==0)
    for j,k in {'Defense','LandUnits','AirUnits','Expansion','All'} do
        local share=(n+j)%5/16
        base:AddResourceManagerType(k,'ENERGY',share,n+j)
        base:AddResourceManagerType(k,'MASS',j/32,10+j)
    end
end
)lua";

template<class T> int Cases(int argc,char** argv) {
    U n=argc>1 ? std::atoi(argv[1]):128;
    for (U i=0;i<n;++i) {
        T instance(i);
        for (U r:{0,1}) {
            instance.Share(float(i+30),r);
            instance.Show(r);
            instance.Fill(r);
            instance.Show(r);
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace baseinit
