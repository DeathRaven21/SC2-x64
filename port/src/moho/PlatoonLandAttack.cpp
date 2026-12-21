#include "PlatoonLandAttack.h"
#include "AiSkirmishStrategicManager.h"
#include "BoundsTree.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "PlatoonOrders.h"
#include "PlatoonTeleport.h"
#include "PlatoonTransport.h"
#include "PlatoonTransportTask.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"

namespace Moho {
namespace {
float HorizontalSq(const gpg::Vector3& a,const gpg::Vector3& b) {
    float x=a.x-b.x,z=a.z-b.z;
    return z*z+x*x;
}
void StopAttackSquad(CPlatoon& platoon) {
    if (auto* squad=platoon.GetSquad(SQUADCLASS_Attack)) squad->Stop();
}
} // namespace

// 0x8de820. Alternate land plan for standard attack formations.
PlatoonLandAttackTask::PlatoonLandAttackTask(PlatoonTask& parent) : PlatoonTask(&parent) {
    mPlatoon->mFlag12F=true;
    if (auto* squad=mPlatoon->GetSquad(SQUADCLASS_Attack)) {
        std::vector<EntityCategory> priorities;
        for (auto* name:{"SHIELD STRUCTURE","MASSEXTRACTION","DEFENSE","LAND EXPERIMENTAL","ALLUNITS -AIR"})
            priorities.push_back(mSim->mRules->ParseCategory(name));
        squad->mTargetPriorities=std::move(priorities);
    }
    mSearchRadius=75.f;
}

void PlatoonLandAttackTask::Reset() {
    mPhase=0;
    mTravelTime=0;
    mMoving=false;
    mResult={};
}

int PlatoonLandAttackTask::Plan() {
    if (mMoving && (!draw::CompareVectorBytes(mGoal,{}) ||
                    !(HorizontalSq(mGoal,PlatoonPosition(*mPlatoon))<625.f))) {
        mPhase+=2;
        return kTaskAgain;
    }
    mTravelTime=0;
    mRoute.clear();
    auto* manager=mPlatoon->mArmy->GetBrain()->GetStrategicManager();
    manager->AttackRoute(*mPlatoon,mRoute);
    if (mRoute.empty()) return 50;
    mGoal=mRoute.back();
    ++mPhase;
    StopAttackSquad(*mPlatoon);
    mMergeTime+=1.f;
    return 10;
}

int PlatoonLandAttackTask::Move() {
    auto distance=HorizontalSq(PlatoonPosition(*mPlatoon),mGoal);
    bool canLift=PlatoonCanUseTransports(*mPlatoon);
    if (distance>40000.f && canLift) {
        new PlatoonTransportTask(*this,mGoal,PlatoonPosition(*mPlatoon));
        ++mPhase;
        return kTaskAgain;
    }
    StopAttackSquad(*mPlatoon);
    mMoving=true;
    for (auto& point:mRoute) AggressiveMovePlatoon(*mPlatoon,point);
    ++mPhase;
    mTravelTime+=3.f;
    mMergeTime+=3.f;
    return 30;
}

int PlatoonLandAttackTask::Engage() {
    auto* target=mTarget.Get();
    if (mTargetTime>5.f || !target || target->IsDestroyed() || target->IsDead()) {
        target=mPlatoon->FindTarget(SQUADCLASS_Attack,ALLIANCE_Enemy,true,
                                    PlatoonPosition(*mPlatoon),mSearchRadius);
        mTarget.Set(target);
        if (target && !target->IsDead()) {
            mMoving=false;
            StopAttackSquad(*mPlatoon);
            auto point=target->GetPosition();
            AttackPlatoon(*mPlatoon,*target,SQUADCLASS_Attack);
            AggressiveMovePlatoon(*mPlatoon,point);
            mTravelTime=0;
            mTargetTime=0;
        }
    }
    if (target && !target->IsDead()) {
        mMergeTime+=.1f;
        mTargetTime+=.1f;
        return 1;
    }
    mTargetTime=0;
    mTarget.Set(nullptr);
    if (mTravelTime>25.f || !mMoving ||
        (draw::CompareVectorBytes(mGoal,{}) && HorizontalSq(mGoal,PlatoonPosition(*mPlatoon))<625.f)) {
        mMoving=false;
        mPhase=0;
        return kTaskAgain;
    }
    mPrevious=PlatoonPosition(*mPlatoon);
    mTravelTime+=3.f;
    mMergeTime+=3.f;
    return 30;
}

int PlatoonLandAttackTask::Execute() {
    if (mMergeTime>=7.5f) {
        mMergeTime=0;
        auto& p=*mPlatoon;
        if (auto* other=p.mArmy->FindMergePlatoon(PlatoonPosition(p),50.f,p,p.mController->mType)) {
            p.Assign(other->Units(),SQUADCLASS_Attack);
            Reset();
        }
    }
    if (mResult==EPlatoonResult(2)) {
        Reset();
        return 10;
    }
    switch (mPhase) {
    case 0: return Plan();
    case 1: return Move();
    case 2: return Engage();
    case 3:
        mPhase=0;
        mMergeTime+=3.f;
        return 30;
    default: return 1;
    }
}
} // namespace Moho
