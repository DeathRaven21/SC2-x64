#pragma once
#include "recon_target_fixture.h"
#include <string>

namespace platoontargetlua {
using namespace porder;
using reconTarget::Scene;
inline constexpr const char* init=R"lua(
local function id(u) return u and u.id or '-' end
local function scan(kind,side,attack,cat)
    return id(p0:FindClosestUnit(kind,side,attack,cat))..
        id(p0:FindFurthestUnit(kind,side,attack,cat))..
        id(p0:FindHighestValueUnit(kind,side,attack,cat))..
        id(p0:FindClosestUnitToBase(kind,side,attack,cat))
end
function sample(i)
    result=scan('Attack','Enemy',false,all)..'/'..scan('Attack','Enemy',true,all)
          ..'/'..scan('Attack','Enemy',nil,odd)..'/'..scan('Attack','Ally',false,all)
    assert(p0:FindClosestUnit('Guard','Enemy',false,all)==nil)
    assert(p0:CanAttackTarget('Guard',nil)==nil)
    for _,target in ipairs({u1,u2,u3,u4}) do
        result=result..(p0:CanAttackTarget('Attack',target) and 'T' or 'F')
    end
end
)lua";
inline Point Actor(Scene s) { return s.n%19 ? s.Position(0):Point{}; }
inline Point Base(Scene s) { return {float((s.n*5)%17),1,float((s.n/7)%13)}; }
template<class D> int Cases(int argc,char** argv) {
    D d;
    U count=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        d.Set(Scene{i});
        d.Run("sample("+std::to_string(i)+")");
        std::puts(d.Result().c_str());
    }
    return 0;
}
} // namespace platoontargetlua
