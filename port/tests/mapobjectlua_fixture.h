#pragma once
#include "proplua_fixture.h"

namespace mapobjectlua {
using namespace freshproduction;
struct Trial : Plan {
    std::string probe;
    explicit Trial(U i) : Plan(i,false,nullptr) {
        records=bounded::records;
        callbacks+="\nfunction unit:OnCreate() actor=self end\n";
        probe="local n="+std::to_string(i)+R"lua(
local p={16.75+math.mod(n,40),3.25,49.125+math.mod(n,11)}
local a=math.mod(n*17,360)-180
if n==0 then a=0 end
local o=CreatePropHPR('rock',p[1],p[2],p[3],a,math.mod(n,96),math.mod(-n,60))
assert(o and actor==o)
local r=CreateProp(p,'rock')
assert(r and actor==r and o~=r)
local t=math.mod(n,2)==0 and 'Mass' or 'Hydrocarbon'
assert(CreateResourceDeposit(t,p[1],p[2],p[3],2)==2)
local first='/textures/splats/mass_marker.dds'
local order=({nil,2.9,-3.1,'4',0})[math.mod(n,5)+1]
local depth=({nil,1.5,-1,'2.7',0})[math.mod(n+2,5)+1]
local owner=({-1,1,'ARMY_1',2,0,1.75,false})[math.mod(n,7)+1]
local duration=({0,-2,.005,.1,.19,6.875})[math.mod(n,6)+1]
local x=2+math.mod(n,6)*.25
local z=1+math.mod(n,14)*.375
local h=a*.0125
assert(select('#',CreateSplat(p,h,first,x,z,200,duration,owner,order))==0)
local d=CreateDecal(p,-h,first,'tex','Diffuse',z,x,150,duration,owner,depth,order)
assert(d and type(d)=='table' and d~=o)
assert(getmetatable(d)==moho.CDecalHandle and d.Destroy==moho.CDecalHandle.Destroy)
if math.mod(n,3)==0 then
    CreateSplat(p,h,'small',2,1,3,0,-1)
    assert(CreateDecal(p,h,'a','','Normals',2,1,3,0,1))
end
local bone=({-1,-2,"-2",nil})[math.mod(n,4)+1]
local delta={x*.125,-.5,z-.625}
assert(select('#',CreateSplatOnBone(o,delta,bone,first,x,z,83,duration,owner))==0)
assert(select('#',CreateSplatOnBone(r,nil,-1,"mark",z,x,10,0,1))==0)
local removed=CreateDecal(p,h,'removable','','Diffuse',x,z,99,duration,owner,depth,order)
assert(select('#',removed:Destroy())==0)
assert(select('#',removed:Destroy())==0)
result=result..' objects'
)lua";
    }
};
} // namespace mapobjectlua
