#pragma once
#include "freshproduction_fixture.h"
#include "scm_fixture.h"

namespace propbones {
using namespace freshproduction;
struct Trial : Plan {
    float origin[7]{},scale[3]{};
    bool parentMesh,childMesh;
    U expected;
    std::string probe;
    explicit Trial(U i) : Plan(i,false,nullptr),parentMesh(i%11!=2),childMesh(i%3!=1) {
        // Keep the inverse translations inside the fixture's terrain and
        // use nonzero mesh extents. The per-bone boxes can still be flat.
        scmtest::Generate(i%13==0 ? i+1:i);
        char* data=scmtest::file.data();
        U count=scmtest::Get(data+44);
        for (U j=0;j<count;++j) {
            auto p=data+scmtest::Get(data+8)+j*108+48;
            for (int k=0;k<3;++k,p+=4)
                scmtest::Put(p,floats::Bits(floats::FromBits(scmtest::Get(p))/512));
        }
        float q[][4]={{1,0,0,0},{.5f,-.5f,.5f,.5f},{0,1,0,0},{.8f,0,.6f,0},{0,0,0,-1},
                      {.70710677f,.70710677f,0,0},{.6f,0,0,.8f}};
        std::memcpy(origin,q[i%std::size(q)],16);
        origin[4]=x;origin[5]=float(i%9)*.375f;origin[6]=z;
        scale[0]=.375f+float(i%13)*.125f;
        scale[1]=1.f+float(i%6)*.25f;
        scale[2]=.5f+float(i%11)*.125f;
        records+=R"(
RegisterPropBlueprint{
 BlueprintId='rock',Source='/rocks/rock_prop.bp',ScriptModule='/class.lua',
 Categories={'LAND'},SizeX=2,SizeY=3,SizeZ=2,
 Display={UniformScale=1.25},Defense={Health=10,MaxHealth=10},
 Footprint={SizeX=1,SizeZ=1,OccupancyCaps=1},
 Physics={BlockPath=false,Destructable=false},
}
)";
        callbacks+=R"(
local created={}
function unit:OnCreate()
    created[#created+1]=self
    assign_mesh(self)
    result=result..'C'
end
function inspect(bone,expected,name,...)
    local actor=created[1]
    local e=entity_methods
    assert(select('#',e.PushOver(actor,...))==0)
    local prop=e.CreatePropAtBone(actor,bone,'ROCK')
    assert(prop and prop==created[2] and prop~=actor)
    local parts={SplitProp(actor,name)}
    assert(#parts==expected and #created==expected+2)
    for j,v in ipairs(parts) do assert(v==created[j+2]) end
end
)";
        static const char* bones[]={"-2","-1","0","1.75","'joint_0'","'joint_1'",
            "'-2'","'0'","'unknown'","false","nil","9999","-3"};
        static const char* pushes[]={"1,0,0,2","0,-1,0,5","-.5,-8,1,.25","0,0,0,0",
            "'1',false,-2,'1.75'","nil,1,2","1,2,3,-1.25","0,1,0,4","-4,.75,1.5,3.25"};
        bool missing=i%10==4;
        expected=parentMesh && !missing ? count:0;
        probe=std::string("inspect(")+bones[i%std::size(bones)]+","+std::to_string(expected)+
              (missing ? ",'missing',":",'ROCK',")+pushes[i%std::size(pushes)]+")";
    }
};
} // namespace propbones
