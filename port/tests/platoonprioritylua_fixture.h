#pragma once
#include "platoon_target_fixture.h"
#include <string>

namespace platoonprioritylua {
using namespace porder;
using ptarget::Scenario;
inline constexpr const char* init=R"lua(
local function id(u) return u and u.id or "-" end
local point={8,0,8}
local function find(side,attack,radius)
    return id(p0:FindPrioritizedUnit("Attack",side,attack,point,radius))
end
function sample(i,r)
    local ordered=({{all},{first,second,all},{second,first},{},{last,first,second,all}})[1+i%5]
    assert(p0:SetPrioritizedTargetList("Attack",ordered)==nil)
    p0:SetPrioritizedTargetList("Attack",false)
    p0:SetPrioritizedTargetList("Guard",{all})
    assert(not p0:FindPrioritizedUnit("Guard","Enemy",false,point,16))
    result=find("Enemy",false,r)..find("Enemy",true,r)..find("Ally",false,r)..find("Neutral",false,r)
    p0:SetPrioritizedTargetList("Attack",{second,first,last})
    result=result.."/"..find("enemy",false,16)..find("Enemy",0,16)..find("Ally",nil,16)
    p0:SetPrioritizedTargetList("Attack",{})
    assert(not p0:FindPrioritizedUnit("Attack","Enemy",false,point,16))
end
)lua";
template<class Driver> int RunTests(int argc,char** argv) {
    Driver d;
    int n=argc>1 ? std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) {
        Scenario s{i};
        d.Set(s);
        d.Run("sample("+std::to_string(i)+","+std::to_string(int(s.Radius()))+")");
        std::puts(d.Result().c_str());
    }
    return 0;
}
} // namespace platoonprioritylua
