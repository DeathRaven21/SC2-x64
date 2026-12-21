#include "PlatoonNUC.h"
#include "AiAttacker.h"
#include "AiMarker.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishItem.h"
#include "AiSkirmishStrategicManager.h"
#include "BoundsTree.h"
#include "CAiBrain.h"
#include "EntityAttach.h"
#include "EntityDB.h"
#include "InfluenceMap.h"
#include "NavigationGoal.h"
#include "PathSearch.h"
#include "PlatoonOrders.h"
#include "STIMap.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitWeapon.h"
#include "WeaponBlueprint.h"

namespace Moho {
// 0x8fc8a0. The launched units stay on the entity database's pruning list.
PlatoonNUCTask::PlatoonNUCTask(PlatoonTask& parent) : PlatoonTask(&parent) {
    mCargo.Link().MoveToTailOf(&mSim->mEntities->mEntitySets);
    mRange=mPlatoon->MaxRange();
    auto units=mPlatoon->Units();
    for (auto* member:units.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (!unit || unit->IsDead()) continue;
        mCannon.Set(unit);
        break;
    }
}

int PlatoonNUCTask::Build(Unit& unit,CAiBrain& brain) {
    auto count=EntityChildren(unit).size();
    float cap=float(brain.GetStrategicManager()->UnitCapRatio());
    if (count>=20 || (cap>.95f && count>=10)) {
        ++mPhase;
        return 10;
    }
    if (unit.mSkirmishItem || unit.HasState(5) || unit.mUnitVariable.mFlags68[3]) return 10;
    auto* base=unit.mSkirmishBase;
    if (!base || !base->mState) return kTaskDone;
    if (cap<1.f) {
        if (auto* item=base->mState->mFactories->Pick(unit)) {
            unit.mSkirmishItem=item;
            item->AddInstance();
            item->Apply(unit,brain);
        }
    }
    return 10;
}

int PlatoonNUCTask::Launch(Unit& unit,SimArmy& army) {
    auto* weapon=unit.WeaponAt(0);
    if (!weapon || !weapon->mBlueprint) return kTaskDone;
    auto& map=*army.GetInfluenceMap();
    auto ring=int(weapon->mAttributes.mMaxRadius/float(map.mCellSize));
    std::vector<ThreatSample> cells;
    map.EnemyThreatsAround(cells,unit.GetPosition(),ring,THREATTYPE_Economy);
    gpg::Vector3 goal{};
    if (army.GetNoRushTicks()<=0) {
        std::int16_t best=-10000;
        for (auto& cell:cells) {
            if (cell.mThreat<=0) continue;
            auto surface=map.ThreatAt(cell.mPosition,1,true,THREATTYPE_AntiSurface,ALLIANCE_Enemy);
            auto economy=map.ThreatAt(cell.mPosition,1,true,THREATTYPE_Economy,ALLIANCE_Enemy);
            auto score=std::int16_t(economy-10*surface);
            if (best>-10000 && best>score) continue;
            auto pos=TruncatedCell(cell.mPosition);
            if (!AdjustPathCell(*mSim,weapon->mBlueprint->mTargetPathType,pos,0xfe,20)) continue;
            gpg::Vector3 point{float(pos.x),mSim->mMap->TerrainSample(pos.x,pos.z),float(pos.z)};
            SCommandTarget target(point);
            if (weapon->RangeCheck(target) || !weapon->CanTarget(target)) continue;
            goal=point;
            best=score;
        }
    }
    if (!draw::CompareVectorBytes(goal,{}) && unit.mSkirmishBase && unit.mSim->mGraphs)
        goal=unit.mSim->mGraphs->Nearest("RallyPoint",unit.mSkirmishBase->mPosition);
    if (!draw::CompareVectorBytes(goal,{})) return 50;

    // 0x7676f0. Take a snapshot before the attack can change attachments.
    auto children=EntityChildren(unit);
    for (auto& link:children)
        if (auto* child=link.Get())
            if (auto* cargo=child->AsUnit()) mCargo.Insert(cargo);
    AttackPlatoon(*mPlatoon,goal);
    ++mPhase;
    return 10;
}

int PlatoonNUCTask::Dispatch(Unit& unit,SimArmy& army) {
    if (!unit.IsIdle()) return 10;
    if (army.GetNoRushTicks()<=0) {
        auto* group=army.MakePlatoon("","");
        auto& squad=group->AddSquad(SQUADCLASS_Attack,"");
        army.RemoveFromPlatoon(mCargo);
        squad.Add(*group,mCargo);
        group->mController->Select(ESKIRMISHPLATOONTASK_NeuralLandAttack);
    }
    mCargo.mMembers.ResetStorage();
    mPhase=0;
    for (auto* squad:mPlatoon->mSquads)
        if (squad && squad->mClass!=SQUADCLASS_Unassigned) squad->Stop();
    auto* weapon=unit.WeaponAt(0);
    if (weapon && weapon->mAttacker) weapon->mAttacker->ClearTarget();
    return 10;
}

int PlatoonNUCTask::Execute() {
    auto* unit=mCannon.Get();
    if (!unit || unit->IsDead()) return kTaskDone;
    if (mPhase>2 || mPhase<0) return 1;
    auto& brain=*unit->mArmy->GetBrain();
    if (!mPhase) return Build(*unit,brain);
    if (mPhase==1) return Launch(*unit,*brain.mArmy);
    return Dispatch(*unit,*brain.mArmy);
}
} // namespace Moho
