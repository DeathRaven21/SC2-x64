#include "PlatoonCargo.h"
#include "AiTransport.h"
#include "GameRules.h"
#include "IssueCommand.h"
#include "Platoon.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "gpg/Log.h"

namespace Moho {
namespace {
UnitSet Carriers(CPlatoon& platoon,int limit) {
    UnitSet result;
    auto& category=platoon.mSim->mRules->LookupCategory("TRANSPORTATION");
    platoon.Select(SQUADCLASS_Scout,category,limit,result);
    return result;
}
} // namespace

CUnitCommandList LoadPlatoonTransports(CPlatoon& platoon,const EntityCategory& category) {
    UnitSet passengers,carriers;
    for (int i=1;i<=5;++i) {
        auto* squad=platoon.GetSquad(ESquadClass(i));
        if (!squad) continue;
        auto members=squad->Units();
        for (auto* member:members.mMembers) {
            auto* unit=static_cast<Unit*>(member);
            if (!unit || unit->IsDead() || unit->IsBeingBuilt()) continue;
            if (!unit->HasCategory("TRANSPORTATION") &&
                category.mSet.Contains(unsigned(unit->GetUnitBlueprint()->mBlueprintOrdinal)))
                passengers.Insert(unit);
            if (unit->HasCategory("TRANSPORTATION")) carriers.Insert(unit);
        }
    }
    CUnitCommandList result;
    if (carriers.mMembers.empty() || passengers.mMembers.empty()) {
        gpg::LOG_Printf("Cannot perform load operation. Attempted to load %d units onto %d transports",
                        int(passengers.mMembers.size()),int(carriers.mMembers.size()));
        return result;
    }
    UnitSet assigned;
    for (auto* member:carriers.mMembers) {
        auto* carrier=static_cast<Unit*>(member);
        auto* transport=carrier->mTransport;
        if (!transport) continue;
        int remaining=transport->FreeSlots();
        UnitSet group;
        for (auto* passenger:passengers.mMembers) {
            auto* unit=static_cast<Unit*>(passenger);
            auto pos=assigned.LowerBound(unit);
            if (pos!=assigned.mMembers.end() && *pos==passenger) continue;
            // The original requires strictly more free space than the unit needs.
            if (transport->CanLoadUnit(unit) && remaining>unit->GetUnitBlueprint()->mTransport.mStorageSize) {
                group.Insert(unit);
                assigned.Insert(unit);
                remaining=int(unsigned(remaining)-unsigned(unit->GetUnitBlueprint()->mTransport.mStorageSize));
            }
            if (!remaining) break;
        }
        group.Insert(carrier);
        SUnitCommand order(UNITCOMMAND_TransportLoadUnits);
        order.mTarget={STITARGET_Entity,carrier->mConstant.mEntity,{}};
        if (auto* command=UNIT_IssueCommand(*platoon.mSim,order,group,false,UNIT_CanIssueCommand))
            result.emplace_back(command);
    }
    return result;
}

CUnitCommandList UnloadPlatoonTransports(CPlatoon& platoon,gpg::Vector3 point) {
    CUnitCommandList result;
    auto carriers=Carriers(platoon,100);
    for (auto* member:carriers.mMembers) {
        UnitSet group;
        group.Insert(static_cast<Unit*>(member));
        SUnitCommand order(UNITCOMMAND_TransportUnloadUnits);
        order.mTarget={STITARGET_Position,{0xf0000000u},point};
        if (auto* command=UNIT_IssueCommand(*platoon.mSim,order,group,false,UNIT_CanIssueCommand))
            result.emplace_back(command);
    }
    return result;
}

void ReturnPlatoonTransports(CPlatoon& platoon,gpg::Vector3 point) {
    auto* pool=platoon.mArmy->FindPlatoon("ArmyPool");
    auto carriers=Carriers(platoon,1000);
    SUnitCommand order(UNITCOMMAND_Move);
    order.mTarget={STITARGET_Position,{0xf0000000u},point};
    UNIT_IssueCommand(*platoon.mSim,order,carriers,false,UNIT_CanIssueCommand);
    if (pool) pool->Assign(carriers,SQUADCLASS_Unassigned);
}
} // namespace Moho
