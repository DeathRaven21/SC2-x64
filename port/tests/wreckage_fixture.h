#pragma once
#include "reclaimlua_fixture.h"
#include "scm_fixture.h"
#include <fstream>
#include <iterator>

namespace wreckage {
using namespace freshproduction;

// The standalone test uses a small caller. The corpus runner substitutes
// the actual members read from the supplied Unit.lua and Prop.lua.
inline std::string members=R"(
CreateWreckageProp=function(self)
    local bp=self:GetBlueprint()
    local w=bp.Wreckage
    if not w.Blueprint then return nil end
    local p=self:GetPosition()
    p[2]=GetSurfaceHeight(p[1],p[3])
    local prop=CreatePropResource(self:GetArmy(),p,w.Blueprint,
        self:GetActualBuildMass()*w.MassMult,self:GetActualBuildEnergy()*w.EnergyMult,
        self:GetActualBuildTime()*w.ReclaimTimeMultiplier)
    prop:AddBoundedProp(prop:GetMassValue())
    prop:SetMaxHealth(bp.Defense.Health)
    prop:SetHealth(self,bp.Defense.Health*w.HealthMult)
    prop:SetVizToNeutrals('Intel')
    prop:SetOrientation(self:GetOrientation(),true)
    prop:SetScale(bp.Display.UniformScale)
    prop:SetCollisionShape('Box',.125,.25,.375,1,1,1)
    prop.AssociatedBP=bp.BlueprintId
    CreateWreckageEffects(self,prop)
    return prop
end,
)";
inline void Source(int argc,char** argv) {
    if (argc<=3) return;
    std::ifstream f(argv[3],std::ios::binary);
    Verify(bool(f));
    members.assign(std::istreambuf_iterator<char>(f),{});
    Verify(!members.empty());
}

struct Trial : reclaimlua::Trial {
    std::string setup;
    bool NoWreck() const { return (order-123)%11==4; }
    bool Water() const { return (order-123)&1; }
    int Layer() const { return Water() ? ((order-123)&2 ? 8:2):1; }
    explicit Trial(U i):reclaimlua::Trial(i) {
        scmtest::Generate(i);
        if (Water()) {
            map.hasWater=true;
            map.elevation=9.f;
            map.BuildPayload(31,0,true);
        }
        if (Layer()==8) {
            records.replace(records.find("LAYER_Land"),10,"LAYER_Water");
            records.insert(records.find("General="),
                "Footprint={SizeX=2,SizeZ=2,OccupancyCaps=8,MinWaterDepth=1,MaxWaterDepth=20},");
        }
        auto index=U(z)*(map.w+1)+U(x);
        map.heights[index]=std::uint16_t(128+i%223);
        spawnHeight=Layer()==8 ? map.elevation:GroundHeight();
        char text[720];
        int n=std::snprintf(text,sizeof text,R"(
CollisionOffsetX=.125,CollisionOffsetY=.25,CollisionOffsetZ=.375,
Wreckage={%s MassMult=%.5f,EnergyMult=%.5f,ReclaimTimeMultiplier=%.5f,
    HealthMult=%.5f,UseCustomMesh=%s,Decay=%d},
Display={UniformScale=%.5f,MeshBlueprintWrecked='missing'},
)",NoWreck()?"":"Blueprint='rock',",.125*(i%9),.25*((i+1)%7),.0625*(1+i%13),
            .125*(1+i%11),i%3?"true":"false",i%5?60:0,.5+.25*(i%5));
        Verify(n>0 && std::size_t(n)<sizeof text);
        records.insert(records.find("General="),text);
        callbacks+=R"(
wreck_class=unit
function unit:OnHealthChanged(a,b) result=result..'H'..a..','..b end
function CreateWreckageEffects(source,target)
    assert(source==actor and target==created)
    result=result..'E'
end
function IsXbox() return false end
)";
        setup=R"(
local class=wreck_class
for k,v in pairs(entity_methods) do if type(v)=='function' then class[k]=v end end
for k,v in pairs(prop_methods) do if type(v)=='function' then class[k]=v end end
class.__index=class
local methods={
)"+members+R"(
}
for k,v in pairs(methods) do if type(v)=='function' then class[k]=v end end
)";
        probe=R"(
local t=GetTerrainType(actor:GetPosition()[1],actor:GetPosition()[3])
t.HeightOffset=.375
result=result..'/'..actor:GetCurrentLayer()
local prop=actor:CreateWreckageProp(0)
if prop then
    assert(prop==created and prop.AssociatedBP=='factory')
    result=result..'/'..prop.AssociatedBP..'/'..prop:GetMassValue()
else
    assert(not created)
    result=result..'/none'
end
)";
    }
};
} // namespace wreckage
