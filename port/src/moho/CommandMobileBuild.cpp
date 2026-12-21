#include "CommandMobileBuild.h"
#include "AiBuilder.h"
#include "AiNavigator.h"
#include "BoundsTree.h"
#include "BuildOccupancy.h"
#include "CommandCosts.h"
#include "CommandDestination.h"
#include "CommandMove.h"
#include "CommandQueue.h"
#include "CommandRepair.h"
#include "CommandTaskFactory.h"
#include "CommandUpgrade.h"
#include "CreationSite.h"
#include "EntityRuntime.h"
#include "EntityScript.h"
#include "GameRules.h"
#include "IssueCommand.h"
#include "MobileBuildSite.h"
#include "NavigationGoal.h"
#include "SimArmy.h"
#include "SimSpawn.h"
#include "SimResources.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include "gpg/RectOps.h"
#include <algorithm>
#include <stdexcept>

namespace Moho {
namespace {
CUnitCommand* Front(Unit& unit) {                                             // 0x798da0
    return unit.mCommandQueue ? unit.mCommandQueue->Front():nullptr;
}
float Radius(const RUnitBlueprint& bp) {
    return std::max(bp.mPhysics.mSkirtSizeX,bp.mPhysics.mSkirtSizeZ)*.5f;
}
double Distance(const Unit& u,const gpg::Vector3& position) {
    auto& p=u.GetPosition();
    float x=p.x-position.x,z=p.z-position.z;
    return draw::Sqrt(x*x+z*z);
}
} // namespace

CUnitMobileBuildTask::CUnitMobileBuildTask(CCommandTask& parent,RUnitBlueprint& bp,
        const gpg::Vector3& position,const Quaternionf& orientation,const gpg::Vector3& rally)
    :CCommandTask(parent),mBuild(*parent.mUnit,"MobileBuild"),mCommand(Front(*parent.mUnit)),
     mBlueprint(&bp),mOrientation(orientation),mRallyOffset(rally) {
    if (!mCommand) throw std::logic_error("mobile build requires a queued command");
    mCommand->Subscribe(*this);
    SetPosition(position);
}

void CUnitMobileBuildTask::SetPosition(const gpg::Vector3& position) {
    auto& footprint=mBlueprint->mFootprint;
    mPosition=footprint.Snap(*mUnit->mSim->mMap,{position.x,position.z});
    SCoordsVec2 center{mPosition.x,mPosition.z};
    mArea=footprint.Bounds(center);
    mSkirt=mBlueprint->SkirtBounds(center);
}

CUnitMobileBuildTask::~CUnitMobileBuildTask() {
    Unsubscribe();
    if (!mUnit) return;
    mUnit->mUnitVariable.mUnknown20&=~(1ll<<UNITSTATE_Building);
    if (mUnit->mBuilder) mUnit->mBuilder->SetBuildPosition({});
    if (auto* target=mTarget.Get()) target->mUnitVariable.mUnknown20&=~(1ll<<UNITSTATE_NoReclaim);
    mBuild.Stop(true);
    if (mUnknown24!=6) CallEntityMethod(*mUnit,"OnFailedToBuild");
    if (mResultOut) *mResultOut=mUnknown24==6 ? AIRESULT_Success:AIRESULT_Fail;
    ReleaseCommandArea(*mUnit);
}

void CUnitMobileBuildTask::OnEvent(ECommandEvent) {
    if (auto* target=mTarget.Get()) {
        target->mUnitVariable.mUnknown20&=~(1ll<<UNITSTATE_NoReclaim);
        mUnit->mUnitVariable.mUnknown2C[3]=0;
        mBuild.Stop(true);
        mTarget.Set(nullptr);
        mWreck.Set(nullptr);
    }
    SetPosition(mCommand->mTarget.Position(false));
    mUnknown24=0;
    Wake(0,false);
}

void CUnitMobileBuildTask::Approach() {
    auto& u=*mUnit;
    if (!u.HasUnitMotion()) return;
    float radius=Radius(*mBlueprint);
    float distance=float(Distance(u,mPosition));
    auto& at=u.GetPosition();
    // The call at 0x6c1e75 computes terrain layers but discards its return.
    mSim->mOccupancy->CenterLayers({at.x,at.z},*u.GetFootprint());
    bool overlap=gpg::Intersects(mSkirt,UnitSkirtBounds(u));
    float reach=u.GetUnitBlueprint()->mEconomy.mMaxBuildDistance;
    ReserveCommandArea(u,mArea,false);
    if (overlap) {
        gpg::Rect2f excluded{mSkirt.x0-1,mSkirt.y0-1,mSkirt.x1+1,mSkirt.y1+1};
        auto point=mPosition;
        if (distance>radius) {
            auto direction=mPosition-at;
            draw::Normalize(direction);
            point=point-direction*(radius+2);
        }
        AdjustCommandDestination(u,point,excluded,u.mArmy->Flag194(),2);
        NavigationGoal goal(FootprintCell(*u.GetFootprint(),point));
        if (!mThread) throw std::logic_error("mobile build move requires a task thread");
        CreateMoveTask(*this,goal,nullptr,false);
    } else if (distance-radius>reach) {
        if (!mThread) throw std::logic_error("mobile build move requires a task thread");
        CreateMoveWithinTask(*this,mPosition,reach+radius);
    } else if (u.mNavigator) u.mNavigator->AbortMove(true);
}

int CUnitMobileBuildTask::Build() {
    if (mBlocked>10 || !mBuild.Fits(*mBlueprint,mArea)) return kTaskDone;
    MobileBuildSite site{*mUnit,*mBlueprint,mPosition};
    if (auto* other=site.InProgress()) {
        if (other->IsBeingBuilt()) {
            auto* factory=dynamic_cast<CommandTaskFactory*>(mSim->mCommandTasks);
            if (!factory) throw std::logic_error("assisting a build requires a command task factory");
            factory->Guard(*this,SCommandTarget(other));
        }
        return kTaskDone;
    }
    ReleaseCommandArea(*mUnit);
    auto& army=*mUnit->mArmy;
    bool water=army.mVariable.mUnknown10D && mBlueprint->mPhysics.mCanIgnoreWaterBuildCap;
    BuildSite result{};
    if (!mSim->mOccupancy->CanBuild(*mBlueprint,mBlueprint->mFootprint,{mPosition.x,mPosition.z},
                                    *mSim->mResources,result,water)) return kTaskDone;
    if (!IsCreationSiteClear(*mSim,mUnit,mArea)) {
        EvacuateCreationSite(*mSim,&army,{mArea.x0-2,mArea.y0-2,mArea.x1+2,mArea.y1+2});
        ++mBlocked;
        ReserveCommandArea(*mUnit,mArea,true);
        return 50;
    }
    if (mUnit->mBuilder && !mUnit->mBuilder->ArmReady()) return 1;
    auto& u=mUnit->mUnitVariable;
    if (u.mFlags68[3] || u.mFlags68[5]) return 10;
    site.RemoveWreckage(mWreck,mBuild.mBonus);
    site.KillObstacles();
    auto& seed=mBlueprint->mGeneral.mSeedUnit.mName;
    auto* bp=seed.empty()?mBlueprint:mUnit->mSim->mRules->FindUnit(RResId(seed.c_str()));
    if (!bp) return kTaskDone;
    if (!mSim->mSpawn) throw std::logic_error("mobile build requires a spawn service");
    SUnitCreationData data(army,*bp,VTransform::Load(mOrientation,mPosition),
                           mUnit->mVariable.mLayer,mUnit,InstantBuild(*mSim));
    mTarget.Set(mSim->mSpawn->CreateUnit(data,true));
    auto* target=mTarget.Get();
    if (!target) return 10;
    target->mUnitVariable.mUnknown20|=1ll<<UNITSTATE_NoReclaim;
    if (auto* wreck=mWreck.Get()) {
        MarkDestroyed(*wreck);
        mWreck.Set(nullptr);
    }
    if (!seed.empty()) CallEntityMethod(*target,"OnSeedUnitBuilt",mBlueprint->mBlueprintId.c_str());
    mBuild.Start(mTarget.Get());
    u.mUnknown20|=1ll<<UNITSTATE_Building;
    mCommand->mUnknown14B=false;
    ++mUnknown24;
    return 1;
}

void CUnitMobileBuildTask::Finish(Unit& target) {
    if (!mBlueprint->mGeneral.mSeedUnit.mName.empty()) {
        CommandUnits list;
        list.Insert(&target);
        SUnitCommand upgrade(UNITCOMMAND_Upgrade);
        upgrade.mBlueprint=mBlueprint;
        UNIT_IssueCommand(*mSim,upgrade,list,true,UNIT_CanIssueCommand);
    } else if (target.mBuilder && target.mBuilder->IsEnabled() &&
               draw::CompareVectorBytes(mRallyOffset,{})) {
        CommandUnits list;
        list.Insert(&target);
        SUnitCommand move(UNITCOMMAND_Move);
        move.mTarget={STITARGET_Position,{0xf0000000},target.GetPosition()+mRallyOffset};
        UNIT_IssueRallyCommand(*mSim,move,list,true);
    }
    if (auto* t=mTarget.Get()) t->mUnitVariable.mUnknown20&=~(1ll<<UNITSTATE_NoReclaim);
    mTarget.Set(nullptr);
}

int CUnitMobileBuildTask::Execute() {
    switch (mUnknown24) {
    case 0:
        if (!mBuild.Fits(*mBlueprint,mArea)) return kTaskDone;
        Approach();
        ++mUnknown24;
        return 1;
    case 1: {
        float radius=Radius(*mBlueprint);
        // In state 1 the x87 subtraction precedes the store to float.
        if (float(Distance(*mUnit,mPosition)-radius)>mUnit->GetUnitBlueprint()->mEconomy.mMaxBuildDistance+radius) {
            if (++mRetries>5) return kTaskDone;
            --mUnknown24;
            return 1;
        }
        if (!mBuild.Fits(*mBlueprint,mArea)) return kTaskDone;
        if (mUnit->mBuilder) {
            auto point=mPosition;
            point.y+=mBlueprint->mSizeY*.5f+mBlueprint->mCollisionOffsetY;
            mUnit->mBuilder->SetBuildPosition(point);
        }
        ++mUnknown24;
        return 0;
    }
    case 2:
        if (mUnit->GetUnitBlueprint()->mEconomy.mNeedToFaceTargetToBuild &&
            !FaceBuildPosition(*mUnit,mPosition)) return 1;
        ++mUnknown24;
        return 0;
    case 3: {
        auto* command=Front(*mUnit);
        if (!command) return kTaskDone;
        if (command->mVariable.mUnknown68<0 && command->mVariable.mUnknown6C<0) {
            if (!CanAffordCommand(mUnit,command,1)) return 1;
            PayForCommand(*mUnit,*command,1);
        }
        ++mUnknown24;
        return 0;
    }
    case 4:
        return Build();
    case 5:
        if (!mBuild.HasLiveTarget()) return kTaskDone;
        if (mUnit->mUnitVariable.mFlags68[5]) return 10;
        if (!mBuild.Step()) return 1;
        if (auto* target=mTarget.Get()) Finish(*target);
        ++mUnknown24;
        return kTaskDone;
    default:
        return kTaskDone;
    }
}

CCommandTask* CommandTaskFactory::MobileBuild(CCommandTask& parent,RUnitBlueprint& bp,
        const gpg::Vector3& position,const Quaternionf& orientation,const gpg::Vector3& rally) {
    return new CUnitMobileBuildTask(parent,bp,position,orientation,rally);
}
} // namespace Moho
