#include "CommandPod.h"
#include "AiTransport.h"
#include "BoundsTree.h"
#include "BuildOccupancy.h"
#include "CommandMove.h"
#include "CommandQueue.h"
#include "CommandRepair.h"
#include "CommandTaskActions.h"
#include "CommandTaskFactory.h"
#include "DrawMath.h"
#include "NavigationGoal.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include <limits>

namespace Moho {
namespace {
constexpr auto assisting=1LL<<UNITSTATE_AssistingCommander;
constexpr auto noHeight=std::numeric_limits<float>::infinity();

void GetPlatform(Unit& pod,ScopedWeakPtr<Unit>& platform) {
    platform.Set(pod.mRelatedUnit.Get());
    if (auto* p=platform.Get();p && !p->HasCategory("PODSTAGINGPLATFORM")) platform.Set(nullptr);
}

void ReleasePlatform(Unit& pod,Unit& platform) {
    if (pod.mUnit77C.Get()==&platform) platform.mTransport->Detach(&pod);
    else if (platform.mTransport) platform.mTransport->RemovePending(&pod,true);
}

template<class Task> int Reserve(Task& t) {
    UnitSet pods;
    pods.Insert(t.mUnit);
    auto& platform=*t.mPlatform.Get();
    if (!platform.mTransport->Reserve(*t.mUnit,-1)) {
        t.mPlatform.Set(nullptr);
        return kTaskDone;
    }
    auto& point=platform.GetPosition();
    platform.mTransport->PlanLoading(pods,{point.x,point.z});
    ++t.mUnknown24;
    return kTaskAgain;
}

// Both approach paths lead the platform by ten ticks. The move task
// and vertical stop use its unadjusted boarding point.
gpg::Vector3 Approach(CCommandTask& task,Unit& platform,bool dock) {
    auto& pod=*task.mUnit;
    auto& transport=*platform.mTransport;
    auto point=transport.BoardingPoint(&pod);
    CreateMoveWithinTask(task,point,dock?15.f:0.f);
    auto& motion=*pod.mUnitMotion;
    if (!dock) motion.mCarrierApproach=1;
    auto destination=point+platform.GetVelocity()*10.f;
    auto direction=transport.BoardingDirection(&pod);
    if (dock) motion.mCarrierApproach=1;
    motion.SetDestination(destination,direction,LAYER_Land);
    motion.mUnknown5C=point.y;
    return point;
}

void AttachPod(CCommandTask& task,Unit& platform) {
    platform.mTransport->Attach(*task.mUnit);
    auto& motion=*task.mUnit->mUnitMotion;
    motion.mCarrierApproach=0;
    motion.SetHeading({});
    motion.mUnknown5C=noHeight;
    ++task.mUnknown24;
}
} // namespace

CUnitPodAssist::CUnitPodAssist(CCommandTask& parent) : CCommandTask(parent),mParent(&parent) {
    mUnit->mUnitVariable.mUnknown20|=assisting;
    GetPlatform(*mUnit,mPlatform);
    mUnknown24=1;
}

CUnitPodAssist::~CUnitPodAssist() {
    if (!mUnit) return;
    Release();
    if (!mUnit->IsDead() || !mUnit->IsDestroyed()) mUnit->mUnitVariable.mUnknown20&=~assisting;
}

void CUnitPodAssist::Release() {
    if (!mUnit->HasUnitMotion()) return;
    auto* related=mUnit->mRelatedUnit.Get();
    if (!related || related->IsDead())
        RequireCommandActions(mSim).Kill(*mUnit,nullptr,"",0);
    else if (auto* platform=mPlatform.Get();platform && !platform->IsDead())
        ReleasePlatform(*mUnit,*platform);
    else mPlatform.Set(related);
    if (!mUnit->IsDead() && mUnit->mUnitMotion) {
        mUnit->mUnitMotion->HoldPosition();
        mUnit->mUnitMotion->mUnknown5C=noHeight;
    }
    mUnknown24=0;
}

bool CUnitPodAssist::HasNextOrder() const {
    return mUnit->mCommandQueue && mUnit->mCommandQueue->Second();
}

CommandTaskFactory& CUnitPodAssist::Factory() const {
    auto* factory=dynamic_cast<CommandTaskFactory*>(mUnit->mSim->mCommandTasks);
    if (!factory) throw std::logic_error("pod assistance needs a command task factory");
    return *factory;
}

bool CUnitPodAssist::AssistNearby() {
    if (!mUnit->mUnitVariable.mFlags68[0] ||
        (mUnit->HasCategory("STATIONASSISTPOD") && (mUnit->mUnitVariable.mUnknown1C&16))) return false;
    gpg::fastvector_n<SpatialHit,20> hits;
    float radius=mUnit->GetUnitBlueprint()->mAI.mGuardScanRadius;
    mUnit->mSim->mOccupancy->QuerySphere({mUnit->GetPosition(),radius},0x100,hits);
    float best=noHeight;
    Unit* chosen=nullptr;
    for (auto& hit:hits) {
        auto* candidate=hit.entity->AsUnit();
        if (!candidate || candidate->IsDead() || candidate==mUnit ||
            !WithinMap(*candidate->mSim->mMap,candidate->GetPosition(),1,mUnit->mArmy->Flag194()) ||
            draw::CompareVectorBytes(candidate->GetPosition(),candidate->mVariable.mTransform44.position) ||
            (candidate->mArmy!=mUnit->mArmy && mUnit->mArmy->AllianceTo(candidate->mArmy)!=ALLIANCE_Ally) ||
            candidate->HasState(UNITSTATE_BeingReclaimed) || candidate->HasState(UNITSTATE_BeingRepaired)) continue;
        const auto& hp=candidate->mVariable.mUnknown1C;
        if (!candidate->IsBeingBuilt() && hp[0]>=hp[1]) {
            auto* focus=candidate->mBuildTarget.Get();
            if (auto* child=focus ? focus->AsUnit():nullptr) candidate=child;
            else if (!candidate->HasState(UNITSTATE_SiloBuildingAmmo)) continue;
        }
        auto delta=mUnit->GetPosition()-candidate->GetPosition();
        float distance=delta.x*delta.x+delta.y*delta.y+delta.z*delta.z;
        if (best>distance) {
            best=distance;
            chosen=candidate;
        }
    }
    if (!chosen) return false;
    Release();
    // A construction target replaces its builder after the exclusions above.
    if (chosen->HasState(UNITSTATE_BeingReclaimed)) Factory().Reclaim(*mParent,SCommandTarget(chosen));
    else Factory().Repair(*mParent,*chosen);
    return true;
}

bool CUnitPodAssist::AssistPlatform() {
    if (!mUnit->mUnitVariable.mFlags68[0]) return false;
    auto* platform=mPlatform.Get();
    auto* target=platform ? platform->mBuildTarget.Get():nullptr;
    if (!target) return false;
    auto* unit=target->AsUnit();
    if ((unit && platform->HasState(UNITSTATE_Repairing)) || platform->HasState(UNITSTATE_Building)) {
        Release();
        if (unit) Factory().Repair(*mParent,*unit);
        else new CUnitRepairTask(*mParent,nullptr);
        return true;
    }
    if (!platform->HasState(UNITSTATE_Reclaiming)) return false;
    Release();
    Factory().Reclaim(*mParent,SCommandTarget(target));
    return true;
}

int CUnitPodAssist::Execute() {
    auto* platform=mPlatform.Get();
    if (mUnit->IsDead() || mUnit->IsDestroyed() ||
        (mUnit->HasUnitMotion() && (!platform || platform->IsDead() || !platform->mTransport)) ||
        HasNextOrder()) return kTaskDone;
    if (mUnit->HasCategory("STATIONASSISTPOD")) {
        if (!mUnit->HasUnitMotion()) {
            AssistNearby();
            return 1;
        }
        if (mUnknown24 && AssistNearby()) return 1;
    } else if (mUnknown24 && AssistPlatform()) return 1;
    switch (mUnknown24) {
    case 0: ++mUnknown24; return 3;
    case 1: return Reserve(*this);
    case 2: {
        auto d=Approach(*this,*platform,false)-mUnit->GetPosition();
        if (draw::Sqrt(d.z*d.z+d.y*d.y+d.x*d.x)<1.5f || mUnit->mVariable.mLayer==LAYER_Land) {
            ++mUnknown24;
            return kTaskAgain;
        }
        return 1;
    }
    case 3: AttachPod(*this,*platform); return 1;
    case 4: return 10;
    default: return 1;
    }
}

CUnitPodDock::CUnitPodDock(CCommandTask& parent) : CCommandTask(parent),mParent(&parent) {
    GetPlatform(*mUnit,mPlatform);
}
CUnitPodDock::~CUnitPodDock() { if (mUnit) Release(); }

void CUnitPodDock::Release() {
    if (!mUnit->HasUnitMotion() || !mPlatform.Get()) return;
    ReleasePlatform(*mUnit,*mPlatform.Get());
    if (!mUnit->IsDead() && !mUnit->IsDestroyed() && mUnit->mUnitMotion) {
        mUnit->mUnitMotion->HoldPosition();
        mUnit->mUnitMotion->mUnknown5C=noHeight;
    }
}

int CUnitPodDock::Execute() {
    auto* platform=mPlatform.Get();
    if (mUnit->IsDead() || mUnit->IsDestroyed() ||
        (mUnit->HasUnitMotion() && (!platform || platform->IsDead() || !platform->mTransport))) return kTaskDone;
    switch (mUnknown24) {
    case 0: return Reserve(*this);
    case 1:
        Approach(*this,*platform,true);
        ++mUnknown24;
        return kTaskAgain;
    case 2: {
        auto point=platform->mTransport->BoardingPoint(mUnit);
        CreateMoveWithinTask(*this,point,0);
        mUnit->mUnitMotion->mCarrierApproach=2;
        mUnit->mUnitMotion->mUnknown5C=point.y;
        ++mUnknown24;
        return kTaskAgain;
    }
    case 3: AttachPod(*this,*platform); return 500;
    case 4: return 500; // Docked pods repeat the long wait until another order removes the task.
    default: return 1;
    }
}

CCommandTask* CommandTaskFactory::PodAssist(CCommandTask& parent) { return new CUnitPodAssist(parent); }
CCommandTask* CommandTaskFactory::PodDock(CCommandTask& parent) { return new CUnitPodDock(parent); }
} // namespace Moho
