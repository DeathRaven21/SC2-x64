#pragma once
#include "freshproduction_fixture.h"
#include <cstring>

namespace scriptfocus {
using namespace freshproduction;
constexpr U slots=3;

struct Trial : Plan {
    std::string begin,change,finish;
    explicit Trial(U i):Plan(i,false,nullptr) {
        if (i%3) records.insert(records.rfind("BuildIconPage="),i%3==1
            ? "ExperienceType='RULEUET_ByDistance',":"ExperienceType='RULEUET_Direct',");
        callbacks+=R"(
units={}
function unit:OnCreate() table.insert(units,self) end
function unit:OnAssignedFocusEntity() result=result..'F' end
)";
        begin="n="+std::to_string(i)+R"(
a,b,c=units[1],units[2],units[3]
function check(...) assert(select('#',...)==0) end
function read()
    for _,key in ipairs({'Normal','normal','Laser','Laser.HE','5',''}) do
        result=result..'/'..a:GetArmorMult(key)
    end
end
read()
check(a:SetCreator(b))
check(a:SetFocusEntity(c))
check(a:TrackDamageToUnit(nil,33))
check(a:TrackDamageToUnit(b,n/16-6.5))
check(a:TrackDamageToUnit(c,'4.375'))
check(a:TrackDamageToUnit(b,3.25))
local keys={'Normal','normal','Laser','Laser.HE',5,''}
key=keys[math.mod(n,6)+1]
check(a:AlterArmor(key,(n-53)/16))
read()
)";
        change=R"(
check(a:ClearFocusEntity())
check(a:ClearFocusEntity())
local args={-1.5,'3.25',false,0,'bad'}
local v=args[math.mod(math.floor(n/6),6)+1]
check(a:AlterArmor(key,v))
check(a:TrackDamageToUnit(b,v))
read()
)";
        finish=R"(
check(a:SetCreator(c))
local peer=units[1+math.mod(n,3)]
check(a:SetFocusEntity(peer))
check(a:SetFocusEntity(peer))
check(a:TrackDamageToUnit(peer,-0.125))
check(a:TrackDamageToUnit(nil))
)";
    }
};
} // namespace scriptfocus
