#pragma once
#include "freshproduction_fixture.h"

namespace reclaimlua {
using namespace freshproduction;
struct Trial : Plan {
    std::string probe;
    bool WithBuilder() const { return (order-123)%3!=0; }
    float Modifier(U index) const {
        return float(int((order+index*3)%11)-1)*.25f;
    }
    explicit Trial(U i) : Plan(i,false,nullptr) {
        records.insert(records.find("BuildRate="),
            "BuildTime="+std::to_string(1+i%23)+".5,MassValue="+std::to_string(7+i%51)+
            ".25,EnergyValue="+std::to_string(13+i%31)+".125,");
        records+=R"(
RegisterPropBlueprint{
 BlueprintId='rock',Source='/rocks/rock_prop.bp',ScriptModule='/class.lua',
 Categories={'LAND','RECLAIMABLE'},SizeX=2,SizeY=3,SizeZ=2,
 Defense={Health=10,MaxHealth=100},Display={UniformScale=1.25},
 Economy={MassValue=55,EnergyValue=9.5,ReclaimTime=23.75},
 Footprint={SizeX=2,SizeZ=2,OccupancyCaps=1},
 Physics={BlockPath=false,Destructable=true},
}
)";
        callbacks+=R"(
function unit:OnLayerChange(new,old) result=result..'L'..new..old end
function unit:OnCreate()
    result=result..'C'
    if not actor then actor=self else created=self end
end
)";
        static const char* armies[]={"1","'ARMY_1'","'1'","0","2","'unknown'","nil","false"};
        static const char* args[]={
            "mass,energy,time","0,-1,2.5","'4.25',nil,false","mass,nil,time",
            "nil,energy,0","-mass,-energy,-time","time,mass,energy","energy"
        };
        char code[1030];
        int n=std::snprintf(code,sizeof code,R"(
if created then actor=created created=nil end
local mass=actor:GetActualBuildMass()*.75
local energy=actor:GetActualBuildEnergy()*.125
local time=actor:GetActualBuildTime()*.5
result=result..':'..actor:GetCurrentLayer()..':'..mass..':'..energy..':'..time
local p=CreatePropResource(%s,{%u.25,%u.5,%u.75},'ROCK',%s)
assert(p and p==created and p~=actor)
)",armies[i%8],120+i%7,i%5,100+i%11,args[(i/8)%8]);
        Verify(n>0 && std::size_t(n)<sizeof code);
        probe.assign(code,n);
    }
};
} // namespace reclaimlua
