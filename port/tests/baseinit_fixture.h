#pragma once
#include "skirmres_fixture.h"
#include <string>

namespace baseinit {
using skirmres::U;
using skirmres::Bits;
using skirmres::Value;
constexpr const char* keys[]{"Zulu","Alpha"};
inline std::string Name(U j) { return "long-skirmish-item-"+std::to_string(j); }
inline bool Include(U i,U j) { return i%7!=0 && ((i>>j)&1); }
inline bool Lookup(U role,const std::string& name) {
    std::printf(" %u(%s)",role,name.c_str());
    return name=="allmatches" || (role==0 && name=="ai/engineer-item-long") ||
           (role>0 && name=="factory") || (role==2 && name=="formation");
}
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
    assert(not base:AddAllSkirmishItems())
    for i,name in {'ALLMATCHES',[[AI\Engineer-Item-Long]],'Factory','Formation','Missing'} do
        assert(not base:AddSkirmishItem(name))
    end
    assert(not base:RequestExcessEconomy())
    assert(not base:SetResourceCap('Defense','ENERGY',n%3+0.5))
    base:SetResourceCap('All','MASS',1)
    base:SetResourceCap('Expansion','MASS',-4)
    function childItems()
        base:SetResourceCap('LandUnits','MASS',n%7)
        if n%4==0 then base:AddAllSkirmishItems() end
        if n%5==0 then base:AddSkirmishItem('formation') end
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
