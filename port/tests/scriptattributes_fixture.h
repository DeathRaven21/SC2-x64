#pragma once
#include "freshproduction_fixture.h"
#include <cstring>

namespace scriptattributes {
using namespace freshproduction;

inline U FloatBits(float f) {
    U bits;
    std::memcpy(&bits,&f,sizeof bits);
    return bits;
}

struct Trial : Plan {
    std::string create,probe,finish;
    bool carrier;
    explicit Trial(U i):Plan(i,false,nullptr),carrier(i%2) {
        records.insert(records.rfind("MaxHealth="),"RepairRegenRate=4.75,DamageReductionMultiplier=1.25,");
        records.insert(records.rfind("BuildIconPage="),"JumpRange=8.5,TeleportRange=18.25,");
        records.insert(records.rfind("MotionType="),"Elevation=6.375,");
        if (i%3) records.insert(records.rfind("BuildIconPage="),"ExperienceTable='standard',");
        if (carrier) {
            records.insert(records.rfind("'MOBILE'"),"'PODSTAGINGPLATFORM',");
            records.insert(records.rfind("Defense="),"Transport={StorageSlots=7},");
        }
        create="n="+std::to_string(i)+R"lua(
actor=CreateInitialArmyUnit(1,'tank')
assert(actor)
local function show(t)
    if not t then result=result..'/none' return end
    result=result..'/'..t.Name..':'..tostring(t.Type)..'='..tostring(t.Value)
    if t.Children then
        local names={}
        for k in pairs(t.Children) do names[#names+1]=k end
        table.sort(names)
        for _,k in ipairs(names) do show(t.Children[k]) end
    end
end
assert(actor:GetStat('Meter',nil)==nil)
show(actor:GetStat('Meter_Hits',123.75))
assert(select('#',actor:SetStat('Meter_Hits',(n-423)/16))==0)
show(actor:GetStat('Meter_Hits',nil))
show(actor:GetStat('Meter_Text','unused'))
actor:SetStat('Meter_Text','sample')
show(actor:GetStat('Meter_Text',nil))
show(actor:GetStat('Meter',nil))
show(actor:GetStat('Meter_Hits','still int'))
local stats={false,1e20,-123.625,126.75,2147483648,0,true}
actor:SetStat('Meter_Hits',stats[math.mod(n,8)+1])
show(actor:GetStat('Meter_Hits',nil))
function actor:OnAwardExperience(amount,total) result=result..'A'..amount..'/'..total end
function snapshot()
    result=result..'/'..actor:GetDamageReductionMultiplier()
        ..'/'..actor:GetWorkProgress()
        ..'/'..actor:GetJumpRange()..'/'..actor:GetTeleportRange()
        ..'/'..actor:GetNumberOfStorageSlots()..'/'..actor:GetNumberOfAvailableStorageSlots()
end
snapshot()
)lua";
        probe=R"lua(
local value=(n-67)/16
actor:SetDamageReductionMultiplier(value)
actor:SetCaptureRate(value+0.25)
actor:SetRepairRegenRate(value+0.5)
actor:SetElevation(value+1.5)
actor:SetWorkProgress(value/8)
actor:AwardExperience(value)
actor:SetJumpRange(value+0.75)
actor:SetTeleportRange(value+1)
actor:SetNumberOfStorageSlots(value+1.25)
snapshot()
)lua";
        finish=R"lua(
local values={true,false,'5.25',-2.5,'bad',0,3.75}
local function arg(j) return values[math.mod(math.floor(n/2)+j,8)+1] end
actor:SetDamageReductionMultiplier(arg(0))
actor:SetCaptureRate(arg(1))
actor:RevertRepairRegenRate()
actor:RevertElevation()
actor:SetWorkProgress(arg(6))
local award={false,'42.75',-2.9,0,0.75,2147483648,4294967808,-4294967808,1e20}
actor:AwardExperience(award[1+math.mod(n,10)])
actor:SetJumpRange(arg(2))
actor:SetTeleportRange(arg(3))
actor:SetNumberOfStorageSlots(arg(4))
snapshot()
)lua";
    }
};
} // namespace scriptattributes
