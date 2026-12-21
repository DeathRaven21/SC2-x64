#include "PlatoonAirAttack.h"
#include "AiSkirmishGlobalUtility.h"
#include "AiSkirmishStrategicManager.h"
#include "BoundsTree.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "PlatoonCarrierBuild.h"
#include "PlatoonOrders.h"
#include "PlatoonTarget.h"
#include "PlatoonTeleport.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include <stdexcept>

namespace Moho {
namespace {
float HorizontalSq(const gpg::Vector3& a,const gpg::Vector3& b) {
    float dx=a.x-b.x,dz=a.z-b.z;
    return dx*dx+dz*dz;
}
} // namespace

// 0x8c4640
PlatoonAirAttackTask::PlatoonAirAttackTask(PlatoonTask& parent) : PlatoonTask(&parent) {
    auto& p=*mPlatoon;
    auto* squad=p.GetSquad(SQUADCLASS_Attack);
    if (!squad) throw std::logic_error("air attack requires an attack squad");
    squad->mTargetPriorities.clear();
    for (auto* name:{"MASSEXTRACTION","EXPERIMENTAL","FACTORY","ALLUNITS"})
        squad->mTargetPriorities.push_back(p.mSim->mRules->ParseCategory(name));
}

int PlatoonAirAttackTask::Delay() {
    mMergeTime+=3.f;
    mCarrierTime+=3.f;
    return 30;
}

int PlatoonAirAttackTask::Plan() {
    auto& p=*mPlatoon;
    if (!p.mSim->mSkirmish->TrySchedulePlatoon(p)) return 1;
    if (mMoving && (!draw::CompareVectorBytes(mGoal,{}) ||
                    !(HorizontalSq(mGoal,PlatoonPosition(p))<625.f))) {
        mPhase+=2;
        return kTaskAgain;
    }
    std::vector<gpg::Vector3> route;
    p.mArmy->GetBrain()->GetStrategicManager()->AttackRoute(p,route);
    if (route.empty()) {
        mGoal={};
        return 50;
    }
    if (auto* squad=p.GetSquad(SQUADCLASS_Attack)) squad->Stop();
    for (auto& point:route) MovePlatoon(p,point,false,true,AllAssignedSquads,true);
    mGoal=route.back();
    mMoving=true;
    ++mPhase;
    return Delay();
}

int PlatoonAirAttackTask::Engage() {
    auto& p=*mPlatoon;
    auto* target=mTarget.Get();
    if (mTargetTime>10.f || !target || target->IsDestroyed() || target->IsDead()) {
        auto all=p.mSim->mRules->LookupCategory("ALLUNITS");
        target=SelectReconTarget(p,SQUADCLASS_Attack,all,PlatoonTargetMetric::Nearest,
                                 ALLIANCE_Enemy,true,PlatoonPosition(p),mSearchRadius);
        mTarget.Set(target);
        if (target && !target->IsDead()) {
            mMoving=false;
            if (auto* squad=p.GetSquad(SQUADCLASS_Attack)) squad->Stop();
            auto point=target->GetPosition();
            AttackPlatoon(p,*target,SQUADCLASS_Attack);
            MovePlatoon(p,point,false,false,AllAssignedSquads,true);
            mTravelTime=0;
            mTargetTime=0;
        }
    }
    if (target && !target->IsDead()) {
        mMergeTime+=.1f;
        mTargetTime+=.1f;
        mCarrierTime+=.1f;
        return 1;
    }
    ++mPhase;
    return Delay();
}

int PlatoonAirAttackTask::Execute() {
    auto& p=*mPlatoon;
    if (mMergeTime>=7.5f) {
        mMergeTime=0;
        if (auto* other=p.mArmy->FindMergePlatoon(PlatoonPosition(p),50.f,p,p.mController->mType)) {
            p.Assign(other->Units(),SQUADCLASS_Attack);
            mPhase=0;
            mTravelTime=0;
            mMoving=false;
            mTargetTime=0;
        }
    }
    if (mCarrierTime>=5.f) {
        mCarrierTime=0;
        StartPlatoonCarriers(*this,*p.mSim);
    }
    switch (mPhase) {
    case 0: return Plan();
    case 1: return Engage();
    case 2: mPhase=0;return Delay();
    default: return 1;
    }
}
} // namespace Moho
