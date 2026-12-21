#include "PlatoonTransport.h"
#include "AiTransport.h"
#include "GameRules.h"
#include "Platoon.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <cstdint>

namespace Moho {
int ArmyPoolTransportSlots(SimArmy& army,int experimentals) {
    auto* pool=army.FindPlatoon("ArmyPool");
    if (!pool) return 0;
    UnitSet transports;
    pool->Select(SQUADCLASS_Unassigned,army.GetSim()->mRules->LookupCategory("TRANSPORTATION"),1000,transports);
    unsigned slots=0;
    for (auto* member:transports.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (unit->mTransport && unit->mTransport->StorageSlots()>0)
            slots+=unit->mTransport->StorageSlots();
        if (unit->HasCategory("EXPERIMENTAL") && experimentals>0) --experimentals;
    }
    return experimentals>0?0:int(slots);
}

bool PlatoonCanUseTransports(CPlatoon& platoon) {
    auto& army=*platoon.mArmy;
    // The category lookup is performed even though the unit list is unfiltered.
    army.GetSim()->mRules->LookupCategory("ALLUNITS -TRANSPORTATION");
    auto units=platoon.Units();
    unsigned slots=0;
    int experimentals=0;
    for (auto* member:units.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        auto size=unit->GetUnitBlueprint()->mTransport.mStorageSize;
        if (size<=0) return false;
        if (unit->HasCategory("EXPERIMENTAL")) ++experimentals;
        slots+=size;
    }
    return ArmyPoolTransportSlots(army,experimentals)>=int(slots);
}

unsigned TeleporterReadyTick(const Unit& unit) {
    // x87 converts the unsigned previous tick to float before adding the cooldown.
    float previous=float(unsigned(unit.mUnitVariable.mUnknown04[4]));
    if (previous==0.f) return 0;
    double ready=double(previous)+double(unit.GetUnitBlueprint()->mGeneral.mTeleportCooldown)*10;
    return (ready>=-0x1p63 && ready<0x1p63)?unsigned(std::int64_t(ready)):0;
}

Unit* FindPlatoonTeleporter(CPlatoon& platoon,gpg::Vector3 goal) {
    auto& army=*platoon.mArmy;
    auto* pool=army.FindPlatoon("ArmyPool");
    auto* sim=army.GetSim();
    if (!pool) return nullptr;
    UnitSet gates;
    pool->Select(SQUADCLASS_Unassigned,sim->mRules->LookupCategory("TELEPORTATION"),10,gates);
    for (auto* member:gates.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        auto& bp=*unit->GetUnitBlueprint();
        if (TeleporterReadyTick(*unit)>unsigned(sim->mTick)) continue;
        auto& p=unit->GetPosition();
        float x=p.x-goal.x,z=p.z-goal.z,r=bp.mAI.mBeaconRange;
        if (r*r>=x*x+z*z) return unit;
    }
    return nullptr;
}
} // namespace Moho
