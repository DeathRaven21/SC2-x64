#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishStrategicManager.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "PlatoonTask.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "gpg/RectOps.h"
#include <cstring>

namespace Moho {
namespace {
// Joining a new unit creates the squad before it leaves the old platoon.
// The manager's Wait and FactoryBuild tasks use the opposite order.
CPlatoon& Join(CAiBrain& brain,Unit& unit,ESquadClass kind) {
    auto& army=*brain.mArmy;
    auto* platoon=army.MakePlatoon("","");
    auto* squad=platoon->GetSquad(kind);
    if (!squad) squad=&platoon->AddSquad(kind,"");
    army.RemoveFromPlatoon(unit);
    UnitSet one;
    one.Insert(&unit);
    squad->Add(*platoon,one);
    return *platoon;
}
} // namespace

void AiEngineerSkirmishManager::Add(Unit& unit) {
    mUnits.Insert(&unit);
    ++mCount;
    Join(*mBrain,unit,SQUADCLASS_Support);
    Assign(unit);
}

void AiFactorySkirmishManager::Add(Unit& unit) {
    mUnits.Insert(&unit);
    Assign(unit);
}

void AiSkirmishBase::AddEngineer(Unit& unit) {
    auto& s=*mState;
    s.mEngineers->Add(unit);
    if (++s.mEngineerCount>=s.mEngineerLimit) s.mNeedEngineer=false;
}

void AiSkirmishBase::AddFactory(Unit& unit) {
    mState->mFactories->Add(unit);
}

void AiSkirmishBase::UnitCompleted(Unit& unit) {
    if (unit.IsDead() || unit.IsDestroyed()) return;
    auto& s=*mState;
    auto& rules=s.Rules();
    auto* bp=unit.GetUnitBlueprint();
    if (!bp) throw std::logic_error("completed unit has no blueprint");
    if (rules.LookupCategory("MASSEXTRACTION").mSet.Contains(bp->mBlueprintOrdinal)) {
        unsigned count=s.OverlappingPoints(unit);
        if (!count) {
            auto* strategy=s.mBrain->GetStrategicManager();
            if (!strategy) throw std::logic_error("extractor has no strategic manager");
            strategy->AssignExtractor(unit);
            return;
        }
        s.mMassBuilt+=count;
    }
    auto structures=rules.ParseCategory("STRUCTURE -FACTORY");
    if (structures.mSet.Contains(bp->mBlueprintOrdinal)) {
        const auto& pos=unit.GetPosition();
        float x=pos.x-mPosition.x,z=pos.z-mPosition.z;
        if (x*x+z*z>s.mRadius*s.mRadius) return;
    }
    unit.mSkirmishBase=this;
    ++s.mUnitCounts[bp->mBlueprintId];
    if (s.mEngineers->IsEngineer(unit) && s.mEngineerCount<s.mEngineerLimit)
        AddEngineer(unit);
    if (s.mFactories->IsFactory(unit)) AddFactory(unit);
    const auto* id=unit.GetBlueprintId();
    if (!std::strcmp(id,"uul0001") || !std::strcmp(id,"ucl0001") || !std::strcmp(id,"uil0001"))
        Join(*s.mBrain,unit,SQUADCLASS_Attack).mController->Select(ESKIRMISHPLATOONTASK_Commander);
    if (!std::strcmp(id,"uum0001") || !std::strcmp(id,"ucm0001") || !std::strcmp(id,"uim0001"))
        Join(*s.mBrain,unit,SQUADCLASS_Attack).mController->Select(ESKIRMISHPLATOONTASK_CommanderHead);
}

void AiSkirmishStrategicManager::AssignExtractor(Unit& unit) {
    for (auto& pair:mBases) {
        auto* base=pair.second;
        if (!base) continue;
        auto local=LocalDeposits(base->mPosition,base->mState->mRadius);
        for (auto& deposit:local) {
            auto& r=deposit.area;
            gpg::Rect2f area{float(r.x0),float(r.y0),float(r.x1),float(r.y1)};
            auto& pos=unit.GetPosition();
            if (!gpg::Overlaps(area,unit.GetUnitBlueprint()->SkirtBounds({pos.x,pos.z}))) continue;
            // A stale snapshot with a matching skirt but no footprint would
            // recurse indefinitely through the original completion routine.
            if (base->mState->OverlappingPoints(unit)) base->UnitCompleted(unit);
            break;
        }
    }
}
} // namespace Moho
