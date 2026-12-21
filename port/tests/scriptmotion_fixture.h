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
        create=R"lua(
actor=CreateInitialArmyUnit(1,'tank')
assert(actor)
original=actor:GetNavigator()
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
