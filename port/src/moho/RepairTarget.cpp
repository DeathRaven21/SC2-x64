#include "RepairTarget.h"
#include "AiBuilder.h"
#include "CommandQueue.h"
#include "DrawMath.h"
#include "GameRules.h"
#include "Prop.h"
#include "Unit.h"
#include "SimArmy.h"
#include <algorithm>
#include <cmath>
extern "C" {
#include "lua.h"
}

namespace Moho {
namespace {
int Delay(float seconds) {
    float ticks=std::ceil(seconds*10.f);
    return (ticks>1 && ticks<2147483648.f ? int(ticks) : 1)+1;
}

} // namespace

bool IsReclaimTarget(const Prop* prop,RRuleGameRules& rules) {
    if (!prop || !prop->HasCategory("RECLAIMABLE") || prop->mVariable.mLayer==LAYER_Air)
        return false;
    auto value=prop->Get("AssociatedBP");
    if (value.Type()!=LUA_TSTRING) return false;
    auto* name=value.PushArgument().ToString();
    LuaPop(value.State(),1);
    auto* blueprint=rules.FindUnit(RResId(name));
    return blueprint && blueprint->Query10();
}

bool IsRepairTarget(const Unit* unit) {
    if (!unit || unit->IsDead() || unit->HasState(UNITSTATE_BeingRepaired) ||
        unit->HasState(UNITSTATE_BeingReclaimed) || unit->HasFlag(1)) return false;
    if (unit->IsBeingBuilt()) {
        auto* owner=unit->mRelatedUnit.Get();
        if ((owner && owner->HasCategory("FACTORY")) || unit->HasState(UNITSTATE_HasEngineerBuilding))
            return false;
    }
    // Both the index and the ally bitmap are read through this candidate.
    if (!unit->mArmy || !unit->mArmy->IsAlly(unit->ArmyIndex())) return false;
    auto& state=unit->mVariable;
    return state.mUnknown1C[0]/state.mUnknown1C[1]!=1 || state.mUnknown64!=1;
}

int CAcquireRepairTargetTask::Execute() {
    if (mUnit->mParent.Get()) return 1;
    auto& bp=*mUnit->GetUnitBlueprint();
    int delay=Delay(bp.mBuild.mRepairTargetCheckInterval);
    auto* previous=mUnit->mCommandQueue ? mUnit->mCommandQueue->Front() : nullptr;
    if (!previous) mReclaiming=false;
    else if (!mReclaiming) return delay;
    if (mUnit->HasState(UNITSTATE_Repairing) || mUnit->HasState(UNITSTATE_Hunkered)) return delay;

    bool canReclaim=(!previous || !mReclaiming) && (mUnit->GetAttributes().mCommandCaps&RULEUCC_Reclaim);
    float reach=0;
    if (canReclaim) {
        if (auto* f=mUnit->GetFootprint())
            reach=float(std::max(f->mSizeX,f->mSizeZ))+bp.mEconomy.mMaxBuildDistance;
    }
    auto& sim=*mUnit->mSim;
    if (!sim.mOccupancy) return delay;
    gpg::fastvector_n<SpatialHit,20> hits;
    auto& position=mUnit->GetPosition();
    float radius=mUnit->GetAttributes().mValues[18];                           // +0x78
    sim.mOccupancy->QueryRadius(position,radius+10.f,canReclaim?0x300:0x100,hits);
    Entity* repair=nullptr;
    Entity* reclaim=nullptr;
    float best=0;
    for (const auto& hit:hits) {
        auto* entity=hit.entity;
        auto* candidate=entity->AsUnit();
        auto* prop=entity->AsProp();
        if (!candidate && !prop) continue;
        auto& p=entity->mVariable.mTransform28.position;
        float x=position.x-p.x,z=position.z-p.z;
        float distance=float(draw::Sqrt(x*x+z*z));
        if (candidate) {
            if (candidate==mUnit) continue;
            auto& physics=candidate->GetUnitBlueprint()->mPhysics;
            float size=std::max(physics.mSkirtSizeX,physics.mSkirtSizeZ);
            if (distance-size*.5f>radius) continue;
        }
        if (IsRepairTarget(candidate)) {
            auto& h=candidate->mVariable.mUnknown1C;
            // The FST stores a rounded candidate for the next iteration,
            // but the current comparison still sees the x87 register.
            auto score=static_cast<long double>(candidate->mUnitVariable.mUnknown18)*
                       (1-static_cast<long double>(h[0])/h[1]);
            if (score>=best) {
                best=float(score);
                repair=entity;
            }
        } else if (prop && !repair && distance<reach && sim.mRules && IsReclaimTarget(prop,*sim.mRules)) {
            reclaim=entity;
        }
    }
    if (repair || reclaim) {
        CommandUnits units;
        units.Insert(mUnit);
        SUnitCommand order(repair?UNITCOMMAND_Repair:UNITCOMMAND_Reclaim);
        order.mTarget=SCommandTarget(repair?repair:reclaim).Snapshot();
        UNIT_IssueCommand(sim,order,units,repair && previous,UNIT_CanIssueCommand);
        mReclaiming=!repair;
    }
    return delay;
}
} // namespace Moho
