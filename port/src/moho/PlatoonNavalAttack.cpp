#include "PlatoonNavalAttack.h"
#include "AiSkirmishStrategicManager.h"
#include "BoundsTree.h"
#include "CAiBrain.h"
#include "CommandPath.h"
#include "GameRules.h"
#include "NavigationGoal.h"
#include "PlatoonCarrierBuild.h"
#include "PlatoonOrders.h"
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

// 0x8e20f0
PlatoonNavalAttackTask::PlatoonNavalAttackTask(PlatoonTask& parent) : PlatoonTask(&parent) {
    auto& p=*mPlatoon;
    mMaxRange=p.MaxRange();
    auto* squad=p.GetSquad(SQUADCLASS_Attack);
    if (!squad) throw std::logic_error("naval attack requires an attack squad");
    squad->mTargetPriorities.clear();
    for (auto* name:{"MASSEXTRACTION","NAVAL","ALLUNITS"})
        squad->mTargetPriorities.push_back(p.mSim->mRules->LookupCategory(name));
}

int PlatoonNavalAttackTask::Delay() {
    mCarrierTime+=3.f;
    return 30;
}

int PlatoonNavalAttackTask::Plan() {
    auto& p=*mPlatoon;
    if (mMoving && (!draw::CompareVectorBytes(mGoal,{}) ||
                    !(HorizontalSq(mGoal,PlatoonPosition(p))<625.f))) {
        mPhase+=2;
        return kTaskAgain;
    }
    std::vector<gpg::Vector3> route;
    p.mArmy->GetBrain()->GetStrategicManager()->AttackRoute(p,route);
    if (route.empty()) {
        mGoal={};
        mCarrierTime+=5.f;
        return 50;
    }
    if (auto* squad=p.GetSquad(SQUADCLASS_Attack)) squad->Stop();
    for (auto& point:route) AggressiveMovePlatoon(p,point);
    // AggressiveMovePlatoon may have adjusted the last waypoint's elevation.
    mGoal=route.back();
    mMoving=true;
    ++mPhase;
    return Delay();
}

int PlatoonNavalAttackTask::Engage() {
    auto& p=*mPlatoon;
    auto* target=p.FindTarget(SQUADCLASS_Attack,ALLIANCE_Enemy,true,PlatoonPosition(p),mSearchRadius);
    if (!target) {
        if (mMoving && (!draw::CompareVectorBytes(mGoal,{}) ||
                        !(HorizontalSq(mGoal,PlatoonPosition(p))<2500.f))) {
            auto current=PlatoonPosition(p);
            if (draw::CompareVectorBytes(mPrevious,current)) {
                mPrevious=current;
                return Delay();
            }
            mPrevious={};
        }
        mMoving=false;
        mPhase=0;
        return kTaskAgain;
    }
    auto from=PlatoonPosition(p);
    auto to=target->GetPosition();
    auto type=PlatoonPathMove(p);
    bool connected=type!=PMT_Invalid && PathConnected(*mSim,type,TruncatedCell(from),TruncatedCell(to));
    if (!connected && HorizontalSq(from,to)>mMaxRange*mMaxRange) return Delay();
    mMoving=false;
    if (auto* squad=p.GetSquad(SQUADCLASS_Attack)) squad->Stop();
    auto point=target->GetPosition();
    AttackPlatoon(p,*target,SQUADCLASS_Attack);
    AggressiveMovePlatoon(p,point);
    ++mPhase;
    return Delay();
}

int PlatoonNavalAttackTask::Execute() {
    if (mCarrierTime>=3.f) {
        mCarrierTime=0;
        StartPlatoonCarriers(*this,*mPlatoon->mSim);
    }
    switch (mPhase) {
    case 0: return Plan();
    case 1: return Engage();
    case 2: mPhase=1;return Delay();
    default: return 1;
    }
}
} // namespace Moho
