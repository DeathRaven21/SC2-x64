#include "AiBuilder.h"
#include "AniPose.h"
#include "AniSkel.h"
#include "BoundsTree.h"
#include "BuilderArm.h"
#include "CAiBrain.h"
#include "IssueCommand.h"
#include "CommandQueue.h"
#include "EntityScript.h"
#include "InstanceCounter.h"
#include "SimArmy.h"
#include "Unit.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <stdexcept>

namespace Moho {
namespace {
InstanceCounter builderTasks{"class Moho::LAiBuilderImpl"};                  // 0x65b5e0
InstanceCounter repairTasks{"class Moho::CAcquireRepairTargetTask"};         // 0x65b6d0

bool ValidTransportTarget(Entity* target) {
    return target && (target->HasCategory("FERRYBEACON") ||
                      target->HasCategory("TRANSPORTATION") ||
                      target->HasCategory("AIRSTAGINGPLATFORM"));
}
} // namespace

LAiBuilderImpl::LAiBuilderImpl(CAiBuilderImpl* builder) : CTask(nullptr),mBuilder(builder) {
    builderTasks.Update(1);
}
LAiBuilderImpl::~LAiBuilderImpl() { builderTasks.Update(-1); }
int LAiBuilderImpl::InstanceCount() { return builderTasks.Update(0); }
int LAiBuilderImpl::Execute() {
    mBuilder->mStage.Tick();
    return 1;
}

CAcquireRepairTargetTask::CAcquireRepairTargetTask() : CAcquireRepairTargetTask(nullptr,nullptr) {}
CAcquireRepairTargetTask::CAcquireRepairTargetTask(CAiBuilderImpl* builder,Unit* unit)
    : CTask(nullptr),mUnit(unit),mBuilder(builder) {
    repairTasks.Update(1);
}
CAcquireRepairTargetTask::~CAcquireRepairTargetTask() { repairTasks.Update(-1); }
int CAcquireRepairTargetTask::InstanceCount() { return repairTasks.Update(0); }

CAiBuilderImpl::CAiBuilderImpl(Unit& unit) : mUnit(&unit) {
    auto* brain=unit.mArmy ? unit.mArmy->GetBrain() : nullptr;
    auto* stage=brain ? brain->mTaskStages[3] : nullptr;
    if (!stage) throw std::logic_error("unit builder requires an army builder stage");
    auto driver=std::make_unique<LAiBuilderImpl>(this);
    mThread.Set(stage->NewThread(driver.get(),true));
    driver.release();
}

CAiBuilderImpl::~CAiBuilderImpl() {
    for (auto* task:mRepairTasks) delete task;
    if (auto* thread=mThread.Get()) thread->RemoveAllTasks();
    ClearCommands();
    mSites.Clear();
    for (auto& arm:mArms) delete arm.Get();
}

std::unique_ptr<IAiBuilder> CreateAiBuilder(Unit& unit) {
    return std::make_unique<CAiBuilderImpl>(unit);
}

void TickAiStages(SimArmy& army) {
    army.GetSim();
    if (auto* brain=army.GetBrain())
        for (auto* stage:brain->mTaskStages) if (stage) stage->Tick();
}

void CAiBuilderImpl::InitialRally() {
    auto* bp=mUnit->GetUnitBlueprint();
    if (!bp || !bp->mGeneral.mUseInitialRally) return;
    auto& pose=mUnit->GetTransform();
    auto [w,x,y,z]=pose.rotation;
    gpg::Vector3 forward{(z*x+y*w)*2,(y*z-x*w)*2,1-(x*x+y*y)*2};
    gpg::Vector3 right{1-(z*z+y*y)*2,(y*x+z*w)*2,(z*x-y*w)*2};
    auto offset=forward*bp->mEconomy.mInitialRallyZ+right*bp->mEconomy.mInitialRallyX;
    CommandUnits units;
    units.Insert(mUnit);
    SUnitCommand order(UNITCOMMAND_Move);
    order.mTarget={STITARGET_Position,{0xf0000000u},pose.position+offset};
    UNIT_IssueRallyCommand(*mUnit->mSim,order,units,true);
    mDirty=true;
}

void CAiBuilderImpl::Prune() {
    if (!mEnabled) return;
    for (auto it=mCommands.begin();it!=mCommands.end();) {
        auto* command=it->Get();
        if (command && command->mVariable.mType==UNITCOMMAND_TransportLoadUnits &&
            !ValidTransportTarget(command->mTarget.mEntity.Get())) {
            if (command->mUnits.Erase(mUnit)) command->mDirty=true;
            it=mCommands.erase(it);
            mDirty=true;
        } else {
            ++it;
        }
    }
    if (mCommands.empty()) InitialRally();
}

bool CAiBuilderImpl::HasBuildCommand() const {
    auto* q=mUnit ? mUnit->mCommandQueue : nullptr;
    auto* first=q ? q->Front() : nullptr;
    if (!first) return false;
    auto type=first->mVariable.mType;
    return type==UNITCOMMAND_BuildFactory || type==UNITCOMMAND_BuildMobile ||
           type==UNITCOMMAND_Script || type==UNITCOMMAND_Upgrade;
}

void CAiBuilderImpl::Insert(CUnitCommand& command,int index) {
    AttachCommand(command,mUnit,mCommands,index);
    mDirty=true;
}
bool CAiBuilderImpl::Contains(const CUnitCommand* command) const {
    return command && std::any_of(mCommands.begin(),mCommands.end(),
                                  [command](const auto& p){ return command==p.Get(); });
}
CUnitCommand* CAiBuilderImpl::At(int index) const {
    return index>=0 && index<Size() ? mCommands[index].Get() : nullptr;
}
void CAiBuilderImpl::Remove(CUnitCommand& command) {
    DetachCommand(command,mUnit,mCommands);
    mDirty=true;
}
void CAiBuilderImpl::ClearCommands() {
    while (!mCommands.empty()) {
        auto size=mCommands.size();
        if (auto* cmd=mCommands.back().Get()) DetachCommand(*cmd,mUnit,mCommands);
        // Protect teardown if a command died first or lost its participant.
        if (mCommands.size()==size) mCommands.pop_back();
    }
    mDirty=true;
}

void CAiBuilderImpl::SetBuildPosition(gpg::Vector3 pos) {
    mBuildPosition=pos;
    if (draw::CompareVectorBytes(pos,{})) CallEntityMethod(*mUnit,"OnPrepareArmToBuild");
}
gpg::Vector3 CAiBuilderImpl::BuildPosition() const {
    auto [x,y,z]=mBuildPosition;
    return {gpg::LoadX87(x),gpg::LoadX87(y),gpg::LoadX87(z)};
}

const RUnitBlueprint* CAiBuilderImpl::NearestSite(SOCellPos& result) const {
    if (!mUnit || !mUnit->mSim || !mUnit->mSim->mOccupancy) {
        result={};
        return nullptr;
    }
    return mSites.Nearest(result,*mUnit->mSim->mOccupancy,mUnit->GetPosition());
}

void CAiBuilderImpl::AddArm(const RUnitBlueprintBuildArmManipulator& bp) {
    auto* pose=mUnit->CurrentPose();
    auto* skeleton=pose ? pose->Skeleton() : nullptr;
    if (!skeleton) return;
    int aim=skeleton->FindBone(bp.mAimBone.c_str());
    int pitch=skeleton->FindBone(bp.mPitchBone.c_str());
    int yaw=skeleton->FindBone(bp.mYawBone.c_str());
    if (yaw==-1 || pitch==-1 || aim==-1) return;
    auto arm=std::make_unique<CBuilderArmManipulator>(*mUnit,*mUnit->mSim,yaw,pitch,aim);
    arm->SetLimits(-180,180,bp.mYawSlew*.1f,-90,90,bp.mPitchSlew*.1f);
    arm->SetPriority(5);
    mArms.emplace_back(arm.get());
    arm.release();
    if (bp.mAutoInitiateRepairCommand) {
        auto task=std::make_unique<CAcquireRepairTargetTask>(this,mUnit);
        mStage.NewThread(task.get(),false);
        mRepairTasks.push_back(task.get());
        task.release();
    }
}
void CAiBuilderImpl::SetArmsEnabled(bool enabled) {
    for (auto& link:mArms) if (auto* arm=link.Get()) arm->mEnabled=enabled;
}
CBuilderArmManipulator* CAiBuilderImpl::GetArm(unsigned i) const {
    return i<mArms.size()?mArms[i].Get():nullptr;
}
void CAiBuilderImpl::EnableRepairTasks(bool enabled) {
    for (auto* task:mRepairTasks) {
        if (auto* thread=task->mThread) {
            if (enabled) {
                thread->mPending=0;
                if (thread->mWaiting) thread->StopWaiting();
            } else {
                thread->StartWaiting();
            }
        }
    }
}
} // namespace Moho
