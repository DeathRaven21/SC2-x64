#include "CommandRepair.h"
#include "AiBuilder.h"
#include "AiNavigator.h"
#include "BuildOccupancy.h"
#include "CommandMove.h"
#include "CommandQueue.h"
#include "CommandTaskFactory.h"
#include "DrawBounds.h"
#include "NavigationAgent.h"
#include "NavigationGoal.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include <algorithm>
#include <stdexcept>

namespace Moho {
namespace {
Unit* FactoryOf(Unit& u) {
    if (!u.IsBeingBuilt()) return nullptr;
    auto* maker=u.mRelatedUnit.Get();
    return maker && maker->HasCategory("FACTORY") ? maker:nullptr;
}

float SeparationSq(const Unit& a,const Unit& b) {
    auto& p=a.GetPosition();
    auto& q=b.GetPosition();
    float x=p.x-q.x,z=p.z-q.z;
    return x*x+z*z;
}
float Separation(const Unit& a,const Unit& b) {
    return float(draw::Sqrt(SeparationSq(a,b)));
}
float Skirt(const Unit& u) {
    auto& p=u.GetUnitBlueprint()->mPhysics;
    return std::max(p.mSkirtSizeX,p.mSkirtSizeZ);
}

bool MotionRestricted(Unit& target) {
    if (auto* agent=target.mNavigationAgent; agent &&
        (agent->mUnknown28<=1 || agent->mUnknown28==4)) return true;
    return target.GetUnitBlueprint()->mAir.mCanFly && target.HasState(UNITSTATE_Attacking) &&
           target.mVariable.mLayer==LAYER_Air;
}
} // namespace

bool FaceBuildPosition(Unit& unit,const gpg::Vector3& point) {
    if (!unit.mUnitMotion) throw std::logic_error("turning to build requires unit motion");
    auto axes=draw::RotationAxes(unit.GetTransform().rotation);
    auto forward=draw::Unit({axes.row[2].x,0,axes.row[2].z});
    auto direction=point-unit.GetPosition();
    direction.y=0;
    draw::Normalize(direction);
    float dot=forward.z*direction.z+forward.y*direction.y+forward.x*direction.x;
    if (dot>.95f) {
        unit.mUnitMotion->SetHeading({});
        return true;
    }
    unit.mUnitMotion->SetHeading(direction);
    return false;
}

CUnitRepairTask::CUnitRepairTask(CCommandTask& parent,Unit& target)
    :CUnitRepairTask(parent,&target) {}

CUnitRepairTask::CUnitRepairTask(CCommandTask& parent,Unit* target)
    :CCommandTask(parent),mRepair(*parent.mUnit),mTarget(target) {
    mCommand=mUnit->mCommandQueue ? mUnit->mCommandQueue->Front():nullptr;
    if (mCommand) mCommand->Subscribe(*this);
    mAssisting=mUnit->HasState(UNITSTATE_Guarding) || mUnit->HasState(UNITSTATE_AssistingCommander);
}

CUnitRepairTask::~CUnitRepairTask() {
    Unsubscribe();
    if (!mUnit) return;
    auto& u=mUnit->mUnitVariable;
    u.mUnknown20&=~((1ll<<UNITSTATE_Repairing)|(1ll<<UNITSTATE_Building));
    u.mUnknown2C[3]=0;
    if (mUnit->mBuilder) mUnit->mBuilder->SetBuildPosition({});
    if (mUnknown24==1 && !mStationary) ReleaseCommandArea(*mUnit);
    if (auto* active=mActive.Get()) active->mUnitVariable.mUnknown20&=~(1ll<<UNITSTATE_NoReclaim);
    mRepair.Stop(true);
    if (mResultOut) *mResultOut=mUnknown24==5 ? AIRESULT_Success:AIRESULT_Fail;
}

bool CUnitRepairTask::FullyRestored() const {
    if (auto* u=mTarget.Get()) {
        if (u->GetUnitBlueprint()->mPhysics.mFuelUseTime>0 && u->mUnitVariable.mUnknown2C[0]<1)
            return false;
        if (u->HasCategory("SHIELD")) {
            if (auto* focus=u->mBuildTarget.Get()) {
                auto& health=focus->mVariable.mUnknown1C;
                if (health[1]>health[0]) return false;
            }
        }
    }
    return true;
}

int CUnitRepairTask::Execute() {
    auto* target=mTarget.Get();
    if (!target || target==mUnit) return kTaskDone;
    auto& state=target->mVariable;
    if (state.mUnknown1C[0]==state.mUnknown1C[1] && state.mUnknown64==1) {
        bool check=mAssisting ? mUnknown24<4 && !target->HasState(UNITSTATE_Upgrading):
                                !target->IsBeingBuilt();
        if (check && FullyRestored()) return kTaskDone;
    }
    float range=mUnit->GetAttributes().mValues[18];
    if (MotionRestricted(*target)) {
        if (target->HasState(UNITSTATE_Moving) || target->HasState(UNITSTATE_Teleporting) ||
            target->HasState(UNITSTATE_Attached)) return kTaskDone;
        if (mUnknown24>3 && SeparationSq(*mUnit,*target)>range*range) return kTaskDone;
    }
    if (!target->GetAttributes().mUnknownB6) return kTaskDone;
    auto& u=mUnit->mUnitVariable;
    switch (mUnknown24) {
    case 0:
        if (!mUnit->HasUnitMotion()) {
            if (Separation(*mUnit,*target)-Skirt(*target)*.5f>range) return kTaskDone;
            mStationary=true;
        }
        if (!mUnit->mArmy->Flag194() &&
            !WithinMap(*mUnit->mSim->mMap,target->GetPosition(),0,false)) return 1;
        if (mAssisting) if (auto* maker=FactoryOf(*target)) target=maker;
        if (!mStationary) {
            auto& p=mUnit->GetPosition();
            auto stand=mSim->mOccupancy->CenterLayers({p.x,p.z},*mUnit->GetFootprint());
            float radius=Skirt(*target)*.5f;
            if (!stand || Separation(*mUnit,*target)-radius>range) {
                if (!mThread) throw std::logic_error("moving to repair requires a task thread");
                CreateMoveWithinTask(*this,target->GetPosition(),range+radius-1);
            }
        }
        ++mUnknown24;
        return 0;
    case 1:
        if (!mStationary) {
            ReleaseCommandArea(*mUnit);
            if (auto* maker=FactoryOf(*target)) target=maker;
            if (Separation(*mUnit,*target)-Skirt(*target)*.5f>range) return kTaskDone;
        }
        ++mUnknown24;
        if (mUnit->mNavigator) mUnit->mNavigator->AbortMove(true);
        mActive=mTarget;
        mFocus.Set(target);
        if (mUnit->mBuilder) mUnit->mBuilder->SetBuildPosition(target->WorldPose(-1).position);
        [[fallthrough]];
    case 2:
        if (mUnit->GetUnitBlueprint()->mEconomy.mNeedToFaceTargetToBuild &&
            !FaceBuildPosition(*mUnit,target->GetPosition())) return 1;
        ++mUnknown24;
        return 0;
    case 3: {
        if (mUnit->mBuilder && !mUnit->mBuilder->ArmReady()) return 1;
        if (u.mFlags68[3] || u.mFlags68[5]) return 10;
        auto* active=mActive.Get();
        if (!active || active->HasState(UNITSTATE_BeingRepaired)) return kTaskDone;
        if (target->IsBeingBuilt()) {
            if (auto* maker=FactoryOf(*target)) mGuardCount=unsigned(maker->mGuards.mMembers.size());
            else if (target->HasState(UNITSTATE_HasEngineerBuilding) &&
                     !mUnit->HasCategory("INSIGNIFICANTUNIT")) return kTaskDone;
        }
        active->mUnitVariable.mUnknown20|=1ll<<UNITSTATE_NoReclaim;
        mRepair.Start(active,mFocus.Get());
        u.mUnknown20|=1ll<<UNITSTATE_Repairing;
        ++mUnknown24;
        return 0;
    }
    case 4:
        if (!target->HasState(UNITSTATE_Attached) &&
            Separation(*mUnit,*target)-Skirt(*target)>range*2) return kTaskDone;
        if (auto* maker=FactoryOf(*target)) target=maker;
        if (target->mGuards.mMembers.size()<mGuardCount) {
            mRepair.Stop(true);
            u.mUnknown20&=~(1ll<<UNITSTATE_Building);
            mUnknown24=1;
            return 1;
        }
        if (!mRepair.Step()) return 1;
        ++mUnknown24;
        return kTaskDone;
    default:
        return kTaskDone;
    }
}

void CUnitRepairTask::OnEvent(ECommandEvent) {
    if (auto* active=mActive.Get()) {
        active->mUnitVariable.mUnknown20&=~(1ll<<UNITSTATE_NoReclaim);
        mUnit->mUnitVariable.mUnknown2C[3]=0;
        mRepair.Stop(true);
        mActive.Set(nullptr);
    }
    auto* e=mCommand ? mCommand->mTarget.mEntity.Get():nullptr;
    mTarget.Set(e?e->AsUnit():nullptr);
    mStationary=false;
    mUnknown24=0;
    Wake(0,false);
}

CCommandTask* CommandTaskFactory::Repair(CCommandTask& parent,Unit& target) {
    return new CUnitRepairTask(parent,target);
}
} // namespace Moho
