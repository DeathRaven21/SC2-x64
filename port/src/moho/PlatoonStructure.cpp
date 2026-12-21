#include "PlatoonStructure.h"
#include "AbilityBlueprint.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishStrategicManager.h"
#include "CAiBrain.h"
#include "CommandControl.h"
#include "EntityScript.h"
#include "InfluenceMap.h"
#include "Platoon.h"
#include "PlatoonAbility.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include <limits>

namespace Moho {
namespace {
Unit* FirstLiveUnit(CPlatoon& platoon) {
    auto members=platoon.Units();
    for (auto* entity:members.mMembers) {
        auto* unit=static_cast<Unit*>(entity);
        if (unit && !unit->IsDead()) return unit;
    }
    return nullptr;
}
RAbilityBlueprint* Ready(Unit& unit,const char* id,int tick,bool requireInactive) {
    auto* info=FindUnitAbility(unit,id);
    if (!info || !info->mEnabled || (requireInactive && info->mActivated)) return nullptr;
    return info->CanActivate(tick)?info->mBlueprint:nullptr;
}
float Available(AiSkirmishResourceManager& manager,EEconResource resource) {
    return manager.Available(ESKIRMISHRES_All,resource);
}
} // namespace

PlatoonMagnetTask::PlatoonMagnetTask(PlatoonTask& parent) : PlatoonTask(&parent) {
    mPlatoon->mFlag12F=false;
    mUnit.Set(FirstLiveUnit(*mPlatoon));
}

int PlatoonMagnetTask::Execute() {
    auto* base=mPlatoon->mSkirmishBase;
    auto* unit=mUnit.Get();
    if (!base || !base->mResources || !unit) return kTaskDone;
    auto& army=*mPlatoon->mArmy;
    auto& map=*army.GetInfluenceMap();
    auto point=unit->GetPosition();
    auto inner=map.ThreatAt(point,2,true,THREATTYPE_Land,ALLIANCE_Enemy);
    auto outer=map.ThreatAt(point,3,true,THREATTYPE_Land,ALLIANCE_Enemy);
    auto& global=*army.GetBrain()->GetStrategicManager()->mResources;
    float energy=Available(*base->mResources,ECON_ENERGY)+Available(global,ECON_ENERGY);
    // A threat in the inner ring always selects the pull ability, even if unavailable.
    const char* action=inner>0?"magnet":outer>0?"magnetpush":nullptr;
    if (action) {
        auto* ability=Ready(*unit,action,mSim->mTick,true);
        if (ability && energy>ability->mResource.mOnActivate.mSourceAmount)
            PlatoonAbility(*mPlatoon,action);
    }
    return 50;
}

PlatoonAegisTask::PlatoonAegisTask(PlatoonTask& parent) : PlatoonTask(&parent) {
    mPlatoon->mFlag12F=false;
    mUnit.Set(FirstLiveUnit(*mPlatoon));
}

int PlatoonAegisTask::Execute() {
    auto* unit=mUnit.Get();
    if (!unit || unit->IsDead()) return kTaskDone;
    if (TestEntityMethod(*unit,"ShieldIsOn")) return 50;
    auto& global=*mPlatoon->mArmy->GetBrain()->GetStrategicManager()->mResources;
    float energy=Available(global,ECON_ENERGY);
    auto* ability=Ready(*unit,"rechargeshield",mSim->mTick,false);
    if (ability && energy>ability->mResource.mOnActivate.mSourceAmount)
        PlatoonAbility(*mPlatoon,"rechargeshield");
    return 50;
}

PlatoonMassFabTask::PlatoonMassFabTask(PlatoonTask& parent) : PlatoonTask(&parent) {
    mPlatoon->mFlag12F=false;
    mUnit.Set(FirstLiveUnit(*mPlatoon));
}

int PlatoonMassFabTask::Execute() {
    auto* base=mPlatoon->mSkirmishBase;
    auto* unit=mUnit.Get();
    if (!base || !base->mResources || !unit) return kTaskDone;
    auto& global=*mPlatoon->mArmy->GetBrain()->GetStrategicManager()->mResources;
    float energy=Available(*base->mResources,ECON_ENERGY)+Available(global,ECON_ENERGY);
    float mass=Available(*base->mResources,ECON_MASS)+Available(global,ECON_MASS);
    if ((energy>18000.f && mass<10000.f) || (energy>50000.f && mass<90000.f)) {
        for (auto* name:{"convertenergy","convertenergyid"}) {
            if (!Ready(*unit,name,mSim->mTick,true)) continue;
            PlatoonAbility(*mPlatoon,name);
            break;
        }
    }
    return 10;
}

PlatoonIlluminatorTask::PlatoonIlluminatorTask(PlatoonTask& parent) : PlatoonTask(&parent) {
    mUnit.Set(FirstLiveUnit(*mPlatoon));
}

int PlatoonIlluminatorTask::Execute() {
    auto* unit=mUnit.Get();
    if (!unit || unit->IsDead()) return kTaskDone;
    if (mPhase) return 1;
    auto& global=*mPlatoon->mArmy->GetBrain()->GetStrategicManager()->mResources;
    float energy=Available(global,ECON_ENERGY);
    auto* ability=Ready(*unit,"radaroverdrivexp",mSim->mTick,false);
    if (!ability || !(energy>=ability->mResource.mOnActivate.mSourceAmount)) return 50;
    PlatoonAbility(*mPlatoon,"radaroverdrivexp");
    float ticks=(ability->mDuration+ability->mCooldown)*10.f;
    return ticks>=-0x1p31f && ticks<0x1p31f?int(ticks):std::numeric_limits<int>::min();
}
} // namespace Moho
