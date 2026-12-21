#pragma once
#include "reclaimlua_fixture.h"
#include "scm_fixture.h"

namespace appearance {
using namespace freshproduction;
inline bool modelStream=false;
inline void Input(int argc,char** argv) {
    modelStream=argc>3 && !std::strcmp(argv[3],"--input");
    if (modelStream) _setmode(_fileno(stdin),_O_BINARY);
}

struct Trial : reclaimlua::Trial {
    std::string prepare,visibility;
    std::string name="/test/mesh.scm";
    explicit Trial(U i):reclaimlua::Trial(i) {
        if (modelStream) {
            U h[3]{};
            Verify(std::fread(h,sizeof h,1,stdin)==1);
            Verify(h[0]>0 && h[0]<4096 && h[1]>=64 && h[1]<=(32u<<20));
            name.resize(h[0]);
            scmtest::file.resize(h[1]);
            Verify(std::fread(name.data(),1,h[0],stdin)==h[0]);
            Verify(std::fread(scmtest::file.data(),1,h[1],stdin)==h[1]);
        } else scmtest::Generate(i);
        prepare=R"(
local p=CreatePropResource(1,{93,2,94},'rock',10,15,20)
assert(p==created)
)";
        probe="local i="+std::to_string(i)+R"(
local e=entity_methods
local p=created
if i%3==0 then
    e.SetCollisionShape(p,'Box',.5,2.5,1.5,2.5,3.5,4)
elseif i%3==1 then
    e.SetCollisionShape(p,'Sphere',0,-.5,1,2.75)
else
    e.SetCollisionShape(p,'None')
end
local test=({'Unit','Projectile','Prop','Shield','Script','none','COLLISIONTEST_Unit'})[i%7+1]
assert(select('#',e.SetCollisionTestType(p,test))==0)
if modelStream or i%5==0 then e.SetMesh(p,'<none>')
elseif i%5==1 then e.SetMesh(p,'missing')
elseif i%5==2 then e.SetMesh(p,'')
elseif i%5==3 then e.SetMesh(p,'test<none>/mesh') end
local n=e.GetBoneCount(actor)
result=result..'/bones='..n..','..e.GetBoneCount(p)
for _,v in ipairs({0,n-1,i%math.max(n,1),-1,n,0.75,1.75,'2','unknown'}) do
    result=result..'/'..tostring(e.GetBoneName(actor,v))
end
result=result..'/'..tostring(e.GetBoneName(actor))..'/'..tostring(e.GetBoneName(p,0))
if i%2==0 then assert(select('#',e.RequestRefreshUI(p))==0) end
local q=e.GetPosition(actor,modelStream and 0 or 'joint_0')
boneX,boneY,boneZ=q.x,q.y,q.z
local ok=TryCopyPose(actor,p,i%2==1)
result=result..'/'..tostring(ok)
)";
        visibility="local i="+std::to_string(i)+R"(
local e,p=entity_methods,created
if i%4==0 then assert(select('#',e.HideMesh(p,true))==0)
elseif i%4==1 then assert(select('#',e.ShowMesh(p,false))==0)
else
    local values={true,false,0,1,'',{}}
    assert(select('#',e.SetMeshVisible(p,values[i%7+1]))==0)
end
)";
        if (modelStream) probe="local modelStream=true\n"+probe;
    }
    bool Match() const { return modelStream || (order-123)%7!=1; }
};
} // namespace appearance
