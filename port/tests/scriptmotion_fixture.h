#pragma once
#include "freshproduction_fixture.h"
#include <cstring>

namespace scriptmotion {
using namespace freshproduction;

inline U FloatBits(float f) {
    U bits;
    std::memcpy(&bits,&f,sizeof bits);
    return bits;
}

struct Trial : Plan {
    std::string create,select;
    const char* occupy="actor:OccupyGround(true)";
    const char* clear="actor:OccupyGround(false)";
    const char* activate="actor:CreateNavigator() actor:CreateNavigator()";
    const char* sample=R"lua(
local nav=actor:GetNavigator()
path(actor:CanPathTo(actor))
local x,y,z=actor:GetVelocity()
result=result..'/'..(nav and (nav==original and 'same' or 'new') or 'absent')
    ..':'..x..','..y..','..z
)lua";
    explicit Trial(U i):Plan(i,false,nullptr) {
        if (i%3==1) {
            map.hasWater=1;
            map.elevation=9.f;
            map.BuildPayload(31,0,true);
            records.replace(records.rfind("RULEUMT_Land"),12,"RULEUMT_Water");
            records.replace(records.rfind("'LAND'"),6,"'NAVAL'");
            records.replace(records.rfind("MaxWaterDepth=1"),15,"MaxWaterDepth=100");
        } else if (i%3==2) {
            records.replace(records.rfind("RULEUMT_Land"),12,"RULEUMT_None");
        }
        if (i%5==2) records.replace(records.rfind("Footprint={SizeX=1,SizeZ=1"),26,"Footprint={SizeX=3,SizeZ=2");
        create="n="+std::to_string(i)+R"lua(
actor=CreateInitialArmyUnit(1,'tank')
assert(actor)
original=actor:GetNavigator()
local function v(x) return x==x and tostring(x) or 'nan' end
function path(ok,p,...)
    assert(select('#',...)==0)
    result=result..'/'..tostring(ok)..':'..v(p[1])..','..v(p[2])..','..v(p[3])
end
local a={math.mod(n,68)-1.5,100,math.mod(n*3,66)-1}
local b={32.5,-70,31.5}
path(actor:CanPathTo(a))
path(actor:CanPathTo(b))
path(actor:CanPathTo({-100,92,111}))
path(actor:CanPathToRect(a,b))
path(actor:CanPathToRect(b,a))
)lua";
        const char* types[]={"None","Land","Air","Water","Biped","SurfacingSub","Amphibious","Hover",
                             "Jump","AmphibiousFloating","Special"};
        select="actor:SetMotionType('RULEUMT_"+std::string(types[i%11])+"')";
    }
};

constexpr const char* emerge="actor:SetMotionType('RULEUMT_AmphibiousFloating')";
constexpr const char* air="actor:SetMotionType('RULEUMT_Air')";
constexpr const char* land="actor:SetMotionType('RULEUMT_Land')";
constexpr const char* sea="actor:SetMotionType('RULEUMT_Water')";
} // namespace scriptmotion
