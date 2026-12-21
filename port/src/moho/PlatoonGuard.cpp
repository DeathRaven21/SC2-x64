#include "PlatoonGuard.h"
#include "AiMarker.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishStrategicManager.h"
#include "BoundsTree.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "InfluenceMap.h"
#include "Platoon.h"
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
void Priorities(CPlatoon& p,bool air) {
    auto* attack=p.GetSquad(SQUADCLASS_Attack);
    if (!attack || !p.mSim->mRules) throw std::logic_error("Base guard needs an attack squad and game rules");
    attack->mTargetPriorities={p.mSim->mRules->ParseCategory(air?"EXPERIMENTAL":"LAND EXPERIMENTAL"),
                               p.mSim->mRules->ParseCategory(air?"ALLUNITS":"ALLUNITS -AIR")};
}
float DistanceSquared(const gpg::Vector3& a,const gpg::Vector3& b) {
    float dx=a.x-b.x,dz=a.z-b.z;
    return dx*dx+dz*dz;
}
bool Holding(Unit* target,int ticks,const gpg::Vector3& center,float radius) {
    return target && !target->IsDead() && ticks<50 &&
           DistanceSquared(center,target->GetPosition())<radius*radius;
}
} // namespace

// 0x8c58c0 / 0x8dfa70 / 0x8e2fd0 and 0x8c5be0 / 0x8dfd80 / 0x8e32e0.
PlatoonBaseGuardTask::PlatoonBaseGuardTask(PlatoonTask& parent,ESkirmishPlatoonTaskType type)
    : PlatoonTask(&parent),mAir(type==ESKIRMISHPLATOONTASK_AirGuardBase) {
    mPlatoon->mFlag12F=false;
    Priorities(*mPlatoon,mAir);
}

// 0x8c5d20 / 0x8dfec0 / 0x8e3420.
int PlatoonBaseGuardTask::Execute() {
    auto& p=*mPlatoon;
    auto* base=p.mSkirmishBase;
    if (!base || !base->mState || !base->mState->mActive) return kTaskDone;
    if (mPhase!=0) return 1;
    const auto center=base->mPosition;
    auto rally=mSim->mGraphs?mSim->mGraphs->Nearest("RallyPoint",center):gpg::Vector3{};
    // The original substitutes the base center when either horizontal marker coordinate is zero.
    if (rally.x==0.f || rally.z==0.f) rally=center;

    auto& map=*p.mArmy->GetInfluenceMap();
    float radius=base->mState->mRadius;
    float minimum=3.f*float(map.mCellSize);
    if (minimum>radius) radius=minimum;
    if (Holding(mTarget.Get(),mTicks,center,radius)) {
        mTicks+=10;
        return 10;
    }

    mTarget.Set(p.FindTarget(SQUADCLASS_Attack,ALLIANCE_Enemy,true,center,radius));
    if (auto* target=mTarget.Get()) {
        StopPlatoon(p,AllAssignedSquads);
        auto point=target->GetPosition();
        AggressiveMovePlatoon(p,point);
        if (!mAir || draw::CompareVectorBytes(rally,{}))
            MovePlatoon(p,rally,false,false,SQUADCLASS_Attack,true);
        mTicks=0;
    }
    if (map.ThreatAt(center,int(radius/float(map.mCellSize)),true,THREATTYPE_AntiSurface,
                     ALLIANCE_Enemy)>0 && mTarget.Get() && !mTarget.Get()->IsDead())
        return 10;
    StopPlatoon(p,AllAssignedSquads);
    if (draw::CompareVectorBytes(rally,{})) MovePlatoon(p,rally,false,false,SQUADCLASS_Attack,true);
    if (auto* pool=p.mArmy->FindPlatoon("ArmyPool")) p.TransferTo(*pool);
    return kTaskDone;
}

PlatoonExpansionGuardTask::PlatoonExpansionGuardTask(PlatoonTask& parent) : PlatoonTask(&parent) {
    auto& p=*mPlatoon;
    p.mFlag12F=false;
    mRange=p.MinRange();
    if (mRange>40.f) mRange=40.f;
    auto* strategy=p.mArmy->GetBrain()->GetStrategicManager();
    if (!strategy) throw std::logic_error("Expansion guard needs a strategic manager");
    mExpansion=strategy->BaseNeedingDefenses();
    Priorities(p,false);
}

int PlatoonExpansionGuardTask::Return(AiSkirmishBase* base) {
    if (base && mSim->mGraphs) {
        auto rally=mSim->mGraphs->Nearest("RallyPoint",base->mPosition);
        if (draw::CompareVectorBytes(rally,{}))
            MovePlatoon(*mPlatoon,rally,false,false,SQUADCLASS_Attack,true);
    }
    if (auto* pool=mPlatoon->mArmy->FindPlatoon("ArmyPool")) mPlatoon->TransferTo(*pool);
    return kTaskDone;
}

int PlatoonExpansionGuardTask::Travel() {
    auto& p=*mPlatoon;
    auto* strategy=p.mArmy->GetBrain()->GetStrategicManager();
    if (!mExpansion) {
        StopPlatoon(p,AllAssignedSquads);
        return Return(strategy->FindBase("INITIAL"));
    }
    auto goal=mExpansion->mPosition;
    StopPlatoon(p,SQUADCLASS_Attack);
    auto* initial=strategy->FindBase("INITIAL");
    auto* graphs=mSim->mGraphs;
    if (DistanceSquared(PlatoonPosition(p),goal)>200.f && PlatoonCanUseTransports(p)) {
        new PlatoonTransportTask(*this,goal,initial?initial->mPosition:PlatoonPosition(p));
    } else if (graphs && graphs->HasGraph("LandGraph")) {
        auto from=graphs->NearestNode("LandGraph",PlatoonPosition(p));
        auto to=graphs->NearestNode("LandGraph",goal);
        std::vector<gpg::Vector3> path;
        float length=0.f;
        graphs->FindPath("LandGraph",path,length,from,to,nullptr,THREATTYPE_StructureAntiSurface);
        for (auto& point:path) MovePlatoon(p,point,false,false,SQUADCLASS_Attack,true);
    } else {
        MovePlatoon(p,goal,false,false,SQUADCLASS_Attack,true);
    }
    ++mPhase;
    return 10;
}

int PlatoonExpansionGuardTask::Defend() {
    auto& p=*mPlatoon;
    const auto center=mExpansion->mPosition;
    auto& map=*p.mArmy->GetInfluenceMap();
    int surface=map.ThreatAt(center,0,true,THREATTYPE_StructureAntiSurface,ALLIANCE_Ally);
    int air=map.ThreatAt(center,0,true,THREATTYPE_StructureAntiAir,ALLIANCE_Ally);
    if (surface+air<0) {
        StopPlatoon(p,AllAssignedSquads);
        return Return(p.mSkirmishBase);
    }
    const float radius=mExpansion->mState->mRadius;
    if (Holding(mTarget.Get(),mTicks,center,radius)) {
        mTicks+=10;
        auto* target=mTarget.Get();
        auto here=PlatoonPosition(p);
        if (DistanceSquared(target->GetPosition(),here)<mRange*mRange) {
            if (!mBacking) MovePlatoon(p,here,true,false,SQUADCLASS_Attack,false);
            if (!MovePlatoonInRange(p,target->GetPosition(),mRange).empty()) mBacking=true;
        }
        return 10;
    }
    mBacking=false;
    mTarget.Set(p.FindTarget(SQUADCLASS_Attack,ALLIANCE_Enemy,true,center,radius));
    if (auto* target=mTarget.Get()) {
        StopPlatoon(p,AllAssignedSquads);
        auto point=target->GetPosition();
        AggressiveMovePlatoon(p,point);
        auto home=mExpansion->mPosition;
        MovePlatoon(p,home,false,false,SQUADCLASS_Attack,true);
        mTicks=0;
    }
    return 10;
}

int PlatoonExpansionGuardTask::Execute() {
    if (!mPhase) return Travel();
    if (!mExpansion || !mExpansion->mState) return kTaskDone;
    if (mPhase==1) {
        // The binary compares squared distance with one half of the radius.
        if (DistanceSquared(mExpansion->mPosition,PlatoonPosition(*mPlatoon))>
            mExpansion->mState->mRadius*.5f) return 10;
        ++mPhase;
        return 1;
    }
    return mPhase==2?Defend():1;
}
} // namespace Moho
