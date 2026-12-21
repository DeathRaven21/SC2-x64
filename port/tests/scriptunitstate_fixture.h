#pragma once
#include "freshproduction_fixture.h"

namespace scriptunitstate {
using namespace freshproduction;
struct Trial : Plan {
    std::string create,probe,finish;
    inline static constexpr auto flags=R"lua(
local values={false,true,0,1,'','no',{},nil}
local flag=values[1+math.mod(n,8)]
assert(select('#',actor:SetBuildDisabled(flag))==0)
assert(select('#',actor:SetIgnoreWorldForces(flag))==0)
)lua";
    explicit Trial(U i):Plan(i,false,nullptr) {
        records.insert(0,R"lua(
RegisterAbilityBlueprint { BlueprintId='pulse',Source='/abilities/pulse_ability.bp' }
RegisterAbilityBlueprint { BlueprintId='other',Source='/abilities/other_ability.bp' }
)lua");
        records.insert(records.rfind("Defense="),
            "Abilities={{Blueprint='pulse',Slot='first'},{Blueprint='other',Slot='second'}},");
        create="n="+std::to_string(i)+" actor=CreateInitialArmyUnit(1,'tank') assert(actor)";
        probe=R"lua(
local states={
    'None','Immobile','Moving','Attacking','Guarding','Building',
    'Upgrading','WaitingForTransport','TransportLoading','TransportUnloading','MovingDown','MovingUp',
    'Patrolling','Busy','Attached','BeingReclaimed','Repairing','BeingRepaired',
    'Diving','Surfacing','Teleporting','Ferrying','WaitForFerry','AssistMoving',
    'PathFinding','ProblemGettingToGoal','NeedToTerminateTask','Capturing','BeingCaptured','Reclaiming',
    'AssistingCommander','Refueling','GuardBusy','ForceSpeedThrough','UnSelectable','LandingOnPlatform',
    'CannotFindPlaceToLand','BeingUpgraded','BeingBuilt','NoReclaim','NoCost','BlockCommandQueue',
    'MakingAttackRun','HoldingPattern','SiloBuildingAmmo','Hunkered','Jumping','InLinkup',
    'InKnockback','Escorting','EscortBusy','Resurrectable','AltMotionEnabled','Unpacking',
    'HasEngineerBuilding',
    'Unpacking','Moving','unknown state','UNITSTATE_Busy','unitstate_Moving','',32
}
for i,name in states do
    local v=math.mod(n+i,6)
    local values={false,true,0,'',1}
    actor:SetUnitState(name,values[v+1])
end
local keys={'pulse','other','first','not_a_registered_ability','PuLsE','Other'}
for j,key in keys do
    local flag=math.mod(n+j,3)==0
    actor:SetAbilityEnabled(key,flag)
    result=result..(actor:IsAbilityActive(key) and 'Y' or 'n')
end
)lua";
        finish=R"lua(
actor:SetUnitState('Unpacking',false)
actor:SetUnitState('Moving',true)
actor:SetAbilityEnabled('missing',true)
)lua";
    }
};
} // namespace scriptunitstate
