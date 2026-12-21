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
        if (carrier) {
            records.insert(records.rfind("'MOBILE'"),"'PODSTAGINGPLATFORM',");
            records.insert(records.rfind("Defense="),"Transport={StorageSlots=7},");
        }
        create="n="+std::to_string(i)+R"lua(
actor=CreateInitialArmyUnit(1,'tank')
assert(actor)
function snapshot()
    result=result..'/'..actor:GetDamageReductionMultiplier()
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
actor:SetJumpRange(arg(2))
actor:SetTeleportRange(arg(3))
actor:SetNumberOfStorageSlots(arg(4))
snapshot()
)lua";
    }
};
} // namespace scriptattributes
