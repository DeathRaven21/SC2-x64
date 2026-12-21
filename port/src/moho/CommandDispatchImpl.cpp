#include "CommandDispatchImpl.h"
#include "CommandCosts.h"
#include "Unit.h"
#include <stdexcept>

namespace Moho {
namespace {
CommandTaskServices& Factory(Sim& sim) {
    if (!sim.mCommandTasks)
        throw std::logic_error("simulation has no command task factory");
    return *sim.mCommandTasks;
}

void Resume(CTaskThread* thread) {
    if (thread && thread->mWaiting) {
        thread->mPending=0;
        thread->StopWaiting();
    }
}
} // namespace

IAiCommandDispatchImpl::IAiCommandDispatchImpl(Unit& unit,CUnitCommandQueue* queue)
    : CCommandTask(nullptr,&unit,unit.mSim,nullptr),mQueue(queue) {
    mSim->mTaskStage.NewThread(this,false);
    if (!mQueue) mQueue=unit.mCommandQueue;
    mQueue->Subscribe(*this);
}

IAiCommandDispatchImpl::~IAiCommandDispatchImpl() {
    Unsubscribe();
    if (mThread) mThread->RemoveAllTasks();
}

int IAiCommandDispatchImpl::Execute() {
    if (mIssued) {
        auto* command=mQueue->Front();
        mIssued=false;
        if (!command) return 1;
        auto& order=command->mVariable;
        const bool patrol=order.mType==UNITCOMMAND_Patrol || order.mType==UNITCOMMAND_FormPatrol;
        mQueue->mLastType=order.mType;
        if (mResult==AIRESULT_Fail) {
            if (patrol) {
                mQueue->RotateFront();
            } else {
                RefundCommand(mUnit,command);
                mQueue->PopFront();
            }
        } else if (order.mUnknown64>1) {
            --order.mUnknown64;
            command->mDirty=true;
        } else if (mUnit->mUnitVariable.mFlags68[8] && command->IsNonModuleFactoryBuild()) {
            order.mUnknown64=order.mUnknown60;
            command->mDirty=true;
            mQueue->RotateFront();
            return 1;
        } else if (patrol || (order.mType==UNITCOMMAND_Attack && command->mTarget.mType==STITARGET_Position)) {
            if (mQueue->Second()) mQueue->RotateFront();
            else mQueue->PopFront();
            return 1;
        } else {
            mQueue->PopFront();
        }
    }

    if (mUnit->IsBeingBuilt() || mUnit->IsDead() ||
        mUnit->HasState(14) || mUnit->HasState(41)) return 1;
    if (mQueue->mCommands.empty()) {
        mQueue->mLastType=UNITCOMMAND_None;
        mThread->StartWaiting();
        if (!mIdle) {
            if (mSim->mCommandTasks) mSim->mCommandTasks->BecameIdle(*mUnit);
            mIdle=true;
        }
        return 1;
    }

    auto* command=mQueue->Front();
    if (!command) return 1;
    auto type=command->mVariable.mType;
    if (mUnit->mUnitVariable.mFlags68[3] &&
        (type==UNITCOMMAND_BuildMobile || type==UNITCOMMAND_BuildFactory)) return 1;
    bool affordable=CanAffordCommand(mUnit,command,1);
    if (!affordable && type!=UNITCOMMAND_BuildMobile) {
        mIdle=false;
        return 1;
    }
    auto& services=Factory(*mSim);
    if (affordable) PayForCommand(*mUnit,*command,1);
    mIssued=true;
    mIdle=false;
    mResult=AIRESULT_Unknown;
    services.CreateTask(this,*mUnit,*command);
    return kTaskAgain;
}

void IAiCommandDispatchImpl::Wake() {
    if (!mIssued) Resume(mThread);
}

void IAiCommandDispatchImpl::OnEvent(EUnitCommandQueueStatus status) {
    if (status==0) {
        if (mSim && mSim->mCommandTasks) mSim->mCommandTasks->CommandAdded(*mUnit);
    } else if (status==2 || status==3) {
        CTask::Wake(0,true);
        mIssued=false;
    }
}

IAiCommandILDispatchImpl::IAiCommandILDispatchImpl(Unit& unit)
    : CCommandTask(nullptr,&unit,unit.mSim,nullptr),mQueue(unit.mCommandIL),
      mStage(std::make_unique<CTaskStage>()) {
    mSim->mTaskStage.NewThread(this,false)->StartWaiting();
}

IAiCommandILDispatchImpl::~IAiCommandILDispatchImpl() {
    if (mThread) mThread->RemoveAllTasks();
    // NewThread(..., false) leaves each immediate root unowned. Reclaim the
    // roots even if the dispatcher is destroyed before PruneFinished runs.
    for (auto [task,command]:mTasks) if (!task->mOwned) delete task;
    mTasks.clear();
    mStage.reset();
}

int IAiCommandILDispatchImpl::Execute() {
    mStage->Tick();
    for (auto& slot:mQueue->mCommands) {
        auto* command=slot.Get();
        if (!command) continue;
        if (auto* task=Factory(*mSim).CreateTask(nullptr,*mUnit,*command)) {
            std::unique_ptr<CCommandTask> root(task);
            mStage->NewThread(task,false);
            mTasks[task]=command;
            root.release();
        } else {
            DetachCommand(*command,mUnit);
        }
    }
    mQueue->mCommands.clear();
    PruneFinished();
    if (mStage->mRunning.Empty()) mThread->StartWaiting();
    return 1;
}

void IAiCommandILDispatchImpl::Wake() {
    Resume(mThread);
}

void IAiCommandILDispatchImpl::PruneFinished() {
    for (auto it=mTasks.begin();it!=mTasks.end();) {
        auto [task,command]=*it;
        if (task->mThread) {
            ++it;
        } else {
            DetachCommand(*command,mUnit);
            delete task;
            it=mTasks.erase(it);
        }
    }
}

void IAiCommandILDispatchImpl::DetachAll() {
    mDetached.reserve(mDetached.size()+mTasks.size());
    for (auto [task,command]:mTasks) {
        DetachCommand(*command,mUnit);
        if (!task->mOwned) mDetached.emplace_back(task);
    }
    mTasks.clear();
}
} // namespace Moho
