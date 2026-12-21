#include "CommandReclaim.h"
#include "AiBuilder.h"
#include "AiNavigator.h"
#include "AiReconDB.h"
#include "CommandDestination.h"
#include "CommandMove.h"
#include "CommandQueue.h"
#include "CommandTaskFactory.h"
#include "DrawMath.h"
#include "EntityRuntime.h"
#include "EntityScript.h"
#include "LuaTable.h"
#include "NavigationGoal.h"
#include "Prop.h"
#include "ReconBlip.h"
#include "ScriptObjectCast.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <algorithm>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
constexpr long long reclaiming=1LL<<UNITSTATE_Reclaiming;
constexpr long long beingReclaimed=1LL<<UNITSTATE_BeingReclaimed;

LuaObject Wreckage(Unit& unit) {                                             // 0x6f36c0, 0x6f3ad0
    auto* L=unit.Table().State();
    if (!L) return {};
    lua_pushnumber(L,0);
    LuaObject overkill(L,-1);
    lua_pop(L,1);
    std::vector<LuaObject> values;
    if (unit.Call("CreateWreckageProp",values,overkill) && !values.empty())
        return values.front();
    return {};
}

Entity* ResolveWreckage(const LuaObject& value) {
    if (LuaIsNil(value) || !value.Push()) return nullptr;
    auto* L=value.State();
    Entity* entity=nullptr;
    try { entity=RequireScriptObject<Entity>(L,-1,true); }
    catch (...) { lua_pop(L,1);throw; }
    lua_pop(L,1);
    return entity;
}
} // namespace

CCommandTask* CommandTaskFactory::Reclaim(CCommandTask& parent,const SCommandTarget& target) {
    if (auto* entity=target.mEntity.Get())
        return new CUnitReclaimTask(parent,entity,target.Position(false));
    parent.mResult=AIRESULT_Fail;
    return nullptr;
}

CUnitReclaimTask::CUnitReclaimTask(CCommandTask& parent,Entity* target,gpg::Vector3 position)
    : CCommandTask(parent),mTarget(target),mPosition(position),
      mRequest(std::make_unique<CEconRequest>(*mUnit->mArmy->GetEconomy(),SEconValue{})) {
    mCommand=mUnit->mCommandQueue->Front();
    mCommand->Subscribe(*this);
    if (auto* nav=mUnit->mNavigator) nav->AbortMove(true);
    mPositionOnly=!mTarget.Get();
}

CUnitReclaimTask::~CUnitReclaimTask() {
    if (!mUnit) return;
    Unsubscribe();
    if (auto* e=mTarget.Get())
        if (auto* u=e->AsUnit()) u->mUnitVariable.mUnknown20&=~beingReclaimed;
    if (mUnknown24>=Dismantle && !mActive)
        CallEntityMethod(*mUnit,"OnStopReclaim",mTarget.Get());
    if (auto* b=mUnit->mBuilder) b->SetBuildPosition({});
    SetActive(false);
    mUnit->SetBuildTarget(nullptr);
    mUnit->mUnitVariable.mUnknown20&=~reclaiming;
    mUnit->mUnitVariable.mUnknown2C[3]=0;
}

void CUnitReclaimTask::SetActive(bool active) {
    if (mActive==active) return;
    mActive=active;
    CallEntityMethod(*mUnit,active?"OnStartReclaim":"OnStopReclaim",mTarget.Get());
}

void CUnitReclaimTask::OnEvent(ECommandEvent) {
    SetActive(false);
    auto& order=mCommand->mTarget;
    mTarget.Set(order.mEntity.Get());
    mPosition=order.Position(false);
    mUnit->SetBuildTarget(mTarget.Get());
    mUnit->mUnitVariable.mUnknown2C[3]=0;
    mPositionOnly=!mTarget.Get();
    mUnknown24=Approach;
    if (mThread) {
        mThread->mPending=0;
        if (mThread->mWaiting) mThread->StopWaiting();
    }
}

int CUnitReclaimTask::Done(EAiResult result) {
    if (mResultOut) *mResultOut=result;
    return kTaskDone;
}

void CUnitReclaimTask::MoveClear(gpg::Vector3 p,unsigned width,unsigned depth) {
    float x=float(width>>1),z=float(depth>>1);
    // The exclusion rectangle uses the first two coordinates, even though
    // distance is tested in X/Z. See the loads at 0x6f2399 and 0x6f239f.
    gpg::Rect2f excluded{p.x-x-1,p.y-z-1,p.x+x+1,p.y+z+1};
    auto delta=p-mUnit->GetPosition();
    draw::Normalize(delta);
    p=p-delta*(float(std::max(width,depth)>>1)+2.f);
    AdjustCommandDestination(*mUnit,p,excluded,mUnit->mArmy->Flag194(),2);
    NavigationGoal goal(FootprintCell(*mUnit->GetFootprint(),p));
    CreateMoveTask(*this,goal,nullptr,false);
}

int CUnitReclaimTask::DismantleUnit(Unit& target,float separation) {
    if (separation>mUnit->GetUnitBlueprint()->mEconomy.mMaxBuildDistance)
        return kTaskDone;
    mUnit->mUnitVariable.mUnknown20|=reclaiming;
    mUnit->SetBuildTarget(&target);
    SetActive(true);
    if (!mTarget.Get()) return kTaskDone;
    const auto& hp=target.mVariable.mUnknown1C;
    float ticks=target.GetUnitBlueprint()->mEconomy.mBuildTime*10;
    float damage=hp[1]/(ticks<1.f ? 1.f:ticks);
    float regen=target.GetAttributes().mValues[24];
    if (regen>0) damage=regen*.1f+damage;
    if (damage<hp[0]) {
        target.AdjustHealth(nullptr,-damage);
        if (mTarget.Get()) target.mUnitVariable.mUnknown20|=beingReclaimed;
        return 1;
    }
    SetActive(false);
    if (mUnit->HasState(UNITSTATE_Guarding) || mUnit->HasState(UNITSTATE_AssistingCommander))
        return 1;
    if (!mTarget.Get()) return kTaskDone;
    CallEntityMethod(target,"OnReclaimed",mUnit);
    if (!mTarget.Get()) return kTaskDone;
    auto wreck=Wreckage(target);
    if (mTarget.Get()) MarkDestroyed(target);
    mTarget.Set(ResolveWreckage(wreck));
    if (!LuaIsNil(wreck)) mUnit->SetBuildTarget(mTarget.Get());
    ++mUnknown24;
    return 1;
}

int CUnitReclaimTask::BeginCollection(Entity& target) {
    float time,energy,mass;
    if (auto* u=target.AsUnit()) {
        const auto& values=u->mUnitConstant.mValues;
        time=values[0];mass=values[1];energy=values[2];
    } else if (auto* prop=target.AsProp()) {
        time=prop->mReclaimTime;
        energy=prop->mReclaimEnergy;
        mass=prop->mReclaimMass;
    } else return kTaskDone;
    float ticks=(time/mUnit->GetUnitBlueprint()->mEconomy.mReclaimRate)*10;
    float step=1.f/(ticks<1.f ? 1.f:ticks);
    mIncrement=-step;
    if (energy<0 || mass<0) {
        CallEntityMethod(target,"OnReclaimed",mUnit);
        return kTaskDone;
    }
    mYield.mEnergy=step*energy;
    mYield.mMass=step*mass;
    ++mUnknown24;
    mUnit->mUnitVariable.mUnknown20|=reclaiming;
    SetActive(true);
    if (auto* e=mTarget.Get()) {
        const auto& hp=e->mVariable.mUnknown1C;
        float progress=e->mVariable.mUnknown64;
        float fraction=hp[0]/hp[1];
        e->AdjustProgress((progress>fraction ? fraction:progress)-progress);
    }
    return 1;
}

int CUnitReclaimTask::CollectValue(Entity& target) {
    float amount=mIncrement*mRequest->Fraction();
    auto& progress=mUnit->mUnitVariable.mUnknown2C[3];
    float applied=0;
    if (auto* unit=target.AsUnit()) {
        applied=unit->Materialize(amount);
        if (!mTarget.Get()) return kTaskDone;
        const auto& hp=target.mVariable.mUnknown1C;
        float fraction=hp[0]/hp[1];
        if (target.mVariable.mUnknown64<fraction) fraction=target.mVariable.mUnknown64;
        target.SetHealth(fraction*hp[1]);
        if (!mTarget.Get()) return kTaskDone;
        progress=1.f-target.mVariable.mUnknown64;
        if (hp[0]==0) MarkDestroyed(target);
    } else if (auto* prop=target.AsProp()) {
        applied=prop->Materialize(amount);
        if (mTarget.Get()) progress=1.f-target.mVariable.mUnknown64;
    }
    // A damaged or nearly empty object may supply less than one full tick.
    auto value=mYield;
    float scale=applied/mIncrement;
    for (int i=0;i<3;++i) value[i]*=scale;
    auto* economy=mUnit->mArmy->GetEconomy();
    economy->Give(value,false);
    economy->AddValue50(value);
    return 1;
}

int CUnitReclaimTask::Execute() {
    auto* entity=mTarget.Get();
    Unit* unit=entity ? entity->AsUnit():nullptr;
    if (mPositionOnly) {
        auto* db=mUnit->mArmy->GetRecon();
        if (db && db->Visibility(mPosition,8)) {
            SetActive(false);
            return Done(AIRESULT_Fail);
        }
    } else {
        if ((unit && unit->IsBeingBuilt() && unit->HasState(UNITSTATE_NoReclaim)) ||
            !entity || entity->mUnknown1A1 || (unit && !unit->GetAttributes().mUnknownB4)) {
            SetActive(false);
            return Done(mTarget.Get() ? AIRESULT_Fail:AIRESULT_Success);
        }
        if (!entity->IsBeingBuilt() && entity->mVariable.mLayer==LAYER_Air)
            return Done(AIRESULT_Fail);
    }

    auto p=entity ? entity->mVariable.mTransform28.position:mPosition;
    auto* fp=entity ? entity->GetFootprint():nullptr;
    unsigned width=fp ? fp->mSizeX:2;
    unsigned depth=fp ? fp->mSizeZ:2;
    auto& self=*mUnit->GetFootprint();
    float size=float(std::max(self.mSizeX,self.mSizeZ));
    float other=float(std::max(width,depth));
    auto delta=mUnit->GetPosition()-p;
    float distance=float(draw::Sqrt(delta.x*delta.x+delta.z*delta.z));
    float separation=distance-size-other;
    const auto& bp=*mUnit->GetUnitBlueprint();
    float limit=bp.mEconomy.mMaxBuildDistance;
    float range=other+limit+size;

    switch (mUnknown24) {
    case Approach:
        if (entity && !entity->IsBeingBuilt() &&
            (!entity->HasCategory("RECLAIMABLE") || entity==mUnit)) return Done(AIRESULT_Fail);
        if (separation>limit) CreateMoveWithinTask(*this,p,range);
        else if (separation<1.f) MoveClear(p,width,depth);
        ++mUnknown24;
        return kTaskAgain;
    case InRange:
        if (mPositionOnly || !entity) return Done(AIRESULT_Fail);
        if (mUnit->HasState(UNITSTATE_Patrolling) && range<bp.mAI.mGuardScanRadius)
            range=bp.mAI.mGuardScanRadius;
        if (separation>range) {
            SetActive(false);
            return Done(AIRESULT_Fail);
        }
        if (auto* blip=entity->AsBlip()) {
            entity=blip->mSource.Get();
            mTarget.Set(entity);
            if (!entity) return kTaskDone;
        }
        if (auto* b=mUnit->mBuilder) b->SetBuildPosition(entity->mVariable.mTransform28.position);
        ++mUnknown24;
        return kTaskAgain;
    case Dismantle:
        if (unit) {
            if (mUnit->mBuilder && distance>1 && !mUnit->mBuilder->ArmReady()) return 1;
            return DismantleUnit(*unit,separation);
        }
        ++mUnknown24;
        return 1;
    case Prepare:
        if (mUnit->mBuilder && distance>1 && !mUnit->mBuilder->ArmReady()) return 1;
        return entity ? BeginCollection(*entity):kTaskDone;
    case Collect:
        if (unit && separation>limit) {
            SetActive(false);
            return Done(AIRESULT_Fail);
        }
        return entity ? CollectValue(*entity):kTaskDone;
    default: return kTaskDone;
    }
}
} // namespace Moho
