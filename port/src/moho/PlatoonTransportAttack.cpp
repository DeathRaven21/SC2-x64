#include "PlatoonTransportAttack.h"
#include "ArmyStats.h"
#include "BoundsTree.h"
#include "GameRules.h"
#include "PlatoonHunt.h"
#include "PlatoonOrders.h"
#include "PlatoonTeleport.h"
#include "PlatoonTransport.h"
#include "PlatoonTransportTask.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include <stdexcept>

namespace Moho {
namespace {
float DistanceSq(const CPlatoon& p,const gpg::Vector3& goal) {
    auto pos=PlatoonPosition(p);
    float dx=pos.x-goal.x,dz=pos.z-goal.z;
    return dz*dz+dx*dx;
}
} // namespace

// 0x9021c0 reads named categories from the rules catalog.
PlatoonTransportAttackTask::PlatoonTransportAttackTask(PlatoonTask& parent) : PlatoonTask(&parent) {
    auto& p=*mPlatoon;
    auto* squad=p.GetSquad(SQUADCLASS_Attack);
    if (!squad) throw std::logic_error("transport attack requires an attack squad");
    squad->mTargetPriorities.clear();
    for (auto* name:{"MASSEXTRACTION","LAND EXPERIMENTAL","ALLUNITS -AIR"})
        squad->mTargetPriorities.push_back(p.mSim->mRules->LookupCategory(name));
    mSearchRadius=squad->MaxRange();
}

int PlatoonTransportAttackTask::Attack() {
    auto& p=*mPlatoon;
    auto* target=p.FindTarget(SQUADCLASS_Attack,ALLIANCE_Enemy,true,PlatoonPosition(p),mSearchRadius);
    if (!target) {
        ++mPhase;
        return kTaskAgain;
    }
    mMoving=false;
    if (auto* squad=p.GetSquad(SQUADCLASS_Attack)) squad->Stop();
    auto point=target->GetPosition();
    AggressiveMovePlatoon(p,point);
    AttackPlatoon(p,*target,SQUADCLASS_Attack);
    mPhase=2;
    return kTaskAgain;
}

int PlatoonTransportAttackTask::Move() {
    auto& p=*mPlatoon;
    bool specified=draw::CompareVectorBytes(mGoal,{})!=0;
    bool arrived=specified && DistanceSq(p,mGoal)<25.f;
    if (mMoving && !arrived) {
        ++mPhase;
        return kTaskAgain;
    }
    if ((!specified || arrived) && !SelectPlatoonStart(p,mGoal,true)) {
        ++mPhase;
        return kTaskAgain;
    }
    auto distance=DistanceSq(p,mGoal);
    auto category=mSim->mRules->LookupCategory("TRANSPORTATION");
    auto* active=p.mArmy->GetStats()->Find("Units_Active");
    int count=active?int(active->GetBlueprintStat(category)):0;
    bool canLift=PlatoonCanUseTransports(p);
    if (distance>40000.f && count>0 && canLift) {
        new PlatoonTransportTask(*this,mGoal,PlatoonPosition(p));
        mPhase=0;
        return kTaskAgain;
    }
    if (auto* squad=p.GetSquad(SQUADCLASS_Attack)) squad->Stop();
    AggressiveMovePlatoon(p,mGoal);
    mMoving=true;
    ++mPhase;
    return kTaskAgain;
}

int PlatoonTransportAttackTask::Execute() {
    if (mResult==EPlatoonResult(2)) {
        mPhase=0;
        mResult={};
        return 10;
    }
    switch (mPhase) {
    case 0: return Attack();
    case 1: return Move();
    case 2: mPhase=0;return 30;
    default: return 1;
    }
}
} // namespace Moho
