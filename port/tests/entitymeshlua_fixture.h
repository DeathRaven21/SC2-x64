#pragma once
#include "freshproduction_fixture.h"
#include "scm_fixture.h"

namespace entitymeshlua {
using namespace freshproduction;
struct Trial : Plan {
    std::string probe;
    std::string name="/test/mesh.scm";
    explicit Trial(U i) : Plan(i,false,nullptr) {
        scmtest::Generate(i);
        U count=scmtest::Get(scmtest::file.data()+44);
        callbacks+="\nfunction unit:OnCreate() actor=self end\n";
        probe="local i,n="+std::to_string(i)+","+std::to_string(count)+R"(
local e,u=entity_methods,actor
__blueprints=__blueprints or {}
generated={BlueprintId='hull',N=i}
__blueprints[12345]=nil
assert(select('#',e.GetMeshBlueprint(u))==1)
local first=e.GetMeshBlueprint(u)
assert(first==generated and first.N==i)
generated={BlueprintId='hull2'}
assert(e.GetMeshBlueprint(u)==first)
__blueprints[12345]=false
assert(e.GetMeshBlueprint(u)==generated)
if i%5==0 then assert(select('#',e.SetDrawScale(u))==0)
elseif i%5==1 then assert(select('#',e.SetDrawScale(u,'1.25'))==0)
elseif i%5==2 then assert(select('#',e.SetDrawScale(u,0))==0)
else assert(select('#',e.SetDrawScale(u,(i%23-5)*.3125,3,4))==0) end
local names={'joint_0','joint_'..(n-1),'joint_'..(i%n),0,n-1,1.75,'0','-2',-1,n,'missing',false}
function inspect(j)
    picked=names[j]
    local v=e.GetBonePosition(u,picked)
    bx,by,bz=e.GetPositionXYZ(u,picked)
    assert(v[1]==bx and v[2]==by and v[3]==bz)
    dx,dy,dz=e.GetBoneDirection(u,picked)
end
)";
    }
};
} // namespace entitymeshlua
