#include "CommandCapture.h"
#include "AiBuilder.h"
#include "AiNavigator.h"
#include "CommandMove.h"
#include "CommandQueue.h"
#include "CommandTaskFactory.h"
#include "DrawMath.h"
#include "EntityRuntime.h"
#include "EntityScript.h"
#include "ReconBlip.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitLifecycle.h"
#include "UnitMotion.h"
#include <algorithm>
#include <limits>

namespace Moho {
namespace {
constexpr long long capturing=1LL<<UNITSTATE_Capturing;
constexpr long long beingCaptured=1LL<<UNITSTATE_BeingCaptured;
int Truncate(float v) {
    return v>=-0x1p31f && v<0x1p31f ? int(v):std::numeric_limits<int>::min();
}

template<class Task> void BeginCapture(Task& task,Entity& target) {
    task.mUnit->SetBuildTarget(SCommandTarget(&target).Resolve());
    task.mUnit->SetAttackTarget(target.AsBlip());
    task.mCommand=task.mUnit->mCommandQueue->Front();
    task.mCommand->Subscribe(task);
    task.mRange=task.mUnit->GetAttributes().mValues[19];
}

template<class Task> void EndCapture(Task& task) {
    task.Unsubscribe();
    task.mUnit->SetBuildTarget(nullptr);
    task.mUnit->SetAttackTarget(nullptr);
    task.mUnit->mUnitVariable.mUnknown20&=~capturing;
    task.mUnit->mUnitVariable.mUnknown2C[3]=0;
    task.SetActive(false);
    if (auto* b=task.mUnit->mBuilder) b->SetBuildPosition({});
    ReleaseCommandArea(*task.mUnit);
}

template<class Task> void Retarget(Task& task) {
    task.SetActive(false);
    auto& order=task.mCommand->mTarget;
    task.mTarget.Set(order.Resolve());
    task.mUnit->SetBuildTarget(task.mTarget.Get());
    auto* e=order.mEntity.Get();
    task.mUnit->SetAttackTarget(e ? e->AsBlip():nullptr);
    task.mUnit->mUnitVariable.mUnknown2C[3]=0;
    // The original only resets the displayed fraction. It keeps the work counter.
    task.mUnknown24=0;
    if (task.mThread) {
        task.mThread->mPending=0;
        if (task.mThread->mWaiting) task.mThread->StopWaiting();
    }
}

template<class Task> void SetCaptureActive(Task& task,bool active) {
    if (active==task.mActive) return;
    task.mActive=active;
    auto* e=task.mTarget.Get();
    auto* u=e ? e->AsUnit():nullptr;
    if (!u) return;
    auto rate=task.mUnit->GetUnitBlueprint()->mEconomy.mCaptureRate;
    if (active) {
        u->mUnitVariable.mUnknown20|=beingCaptured;
        u->mCaptureRate+=rate;
        CallEntityMethod(*u,"OnStartBeingCaptured",task.mUnit);
        CallEntityMethod(*task.mUnit,"OnStartCapture",task.mTarget.Get());
    } else if (!u->IsDead() && !u->IsDestroyed()) {
        if (u->mCaptureRate>0) u->mCaptureRate-=rate;
        if (u->HasState(UNITSTATE_BeingCaptured) && !Truncate(u->mCaptureRate))
            u->mUnitVariable.mUnknown20&=~beingCaptured;
        CallEntityMethod(*u,"OnFailedBeingCaptured",task.mUnit);
        CallEntityMethod(*task.mUnit,"OnFailedCapture",task.mTarget.Get());
    }
}

template<class Task> bool AdvanceCapture(Task& task,Unit& u) {
    task.mProgress=int(unsigned(task.mProgress)+unsigned(Truncate(u.mCaptureRate)));
    float fraction=float(task.mProgress)/float(task.mRequired);
    task.mUnit->mUnitVariable.mUnknown2C[3]=std::min(1.f,fraction);
    return task.mProgress>=task.mRequired;
}

template<class Task> void CompleteCapture(Task& task,Entity& e) {
    CallEntityMethod(*task.mUnit,"OnStopCapture",&e);
    if (auto* target=task.mTarget.Get()) CallEntityMethod(*target,"OnStopBeingCaptured",task.mUnit);
    if (auto* target=task.mTarget.Get()) CallEntityMethod(*target,"OnCaptured",task.mUnit);
}
} // namespace

CCommandTask* CommandTaskFactory::Capture(CCommandTask& parent,const SCommandTarget& t) {
    if (auto* e=t.mEntity.Get()) return new CUnitCaptureTask(parent,*e);
    parent.mResult=AIRESULT_Fail;
    return nullptr;
}

CUnitCaptureTask::CUnitCaptureTask(CCommandTask& parent,Entity& target)
    : CCommandTask(parent),mTarget(&target) {
    BeginCapture(*this,target);
}

CUnitCaptureTask::~CUnitCaptureTask() { if (mUnit) EndCapture(*this); }
void CUnitCaptureTask::OnEvent(ECommandEvent) { Retarget(*this); }
void CUnitCaptureTask::SetActive(bool active) { SetCaptureActive(*this,active); }

bool CUnitCaptureTask::OverCap() const {
    auto& army=*mUnit->mArmy;
    if (army.IgnoreUnitCap()) return false;
    auto* e=mTarget.Get();
    auto* u=e ? e->AsUnit():nullptr;
    if (!u) return false;
    float used=army.UnitCapUsed()+u->GetUnitBlueprint()->mGeneral.mCapCost;
    return used>army.UnitCap();
}

bool CUnitCaptureTask::LostContact(Entity& e) const {
    auto* blip=e.AsBlip();
    if (blip) {
        auto* source=blip->mSource.Get();
        if (!source || !source->HasUnitMotion()) return false;
    } else {
        auto* target=e.AsUnit();
        if (!target || !target->HasUnitMotion() || !target->mLifecycle) return false;
        const auto& blips=target->mLifecycle->mReconBlips;
        if (blips.empty()) return false;
        blip=*blips.begin();
    }
    unsigned army=mUnit->ArmyIndex();
    return blip && (army>=blip->mPerArmy.size() || !(blip->mPerArmy[army].mFlags&15));
}

int CUnitCaptureTask::Stop(EAiResult result) {
    // Missing or no longer capturable targets signal success with the captor
    // itself as the callback argument. The failure path uses the target.
    CallEntityMethod(*mUnit,"OnStopCapture",result==AIRESULT_Success ? mUnit:mTarget.Get());
    if (mResultOut && result!=AIRESULT_Unknown) *mResultOut=result;
    return kTaskDone;
}

int CUnitCaptureTask::Execute() {
    auto* e=mTarget.Get();
    auto* u=e ? e->AsUnit():nullptr;
    if (!e || (u && !u->GetAttributes().mUnknownB5) || OverCap() || LostContact(*e))
        return Stop(AIRESULT_Success);
    if (!e->mArmy || e->mVariable.mLayer==LAYER_Air ||
        mUnit->mArmy->AllianceTo(e->mArmy)==ALLIANCE_Ally) return Stop(AIRESULT_Fail);

    auto p=e->mVariable.mTransform28.position;
    auto delta=p-mUnit->GetPosition();
    auto& fp=*e->GetFootprint();
    float radius=float(std::max(fp.mSizeX,fp.mSizeZ)>>1);
    float distance=float(draw::Sqrt(delta.x*delta.x+delta.z*delta.z))-radius;
    if (u && u->HasState(UNITSTATE_BeingCaptured)) {
        if (distance>mRange*2) return Stop(AIRESULT_Fail);
        if (!mUnit->HasState(UNITSTATE_Capturing) || mUnknown24==InRange || mUnknown24==Ready)
            return Stop(AIRESULT_Unknown);
    }

    switch (mUnknown24) {
    case Approach:
        if (distance>mRange) CreateMoveWithinTask(*this,p,mRange+radius);
        else if (auto* nav=mUnit->mNavigator) nav->AbortMove(true);
        break;
    case InRange:
        if (distance>mRange) {
            if (mResultOut) *mResultOut=AIRESULT_Fail;
            return kTaskDone;
        }
        if (auto* blip=e->AsBlip()) {
            u=blip->mSource.Get();
            mTarget.Set(u);
        }
        if (!u || u->IsDead() || u->IsDestroyed() || OverCap()) return kTaskDone;
        if (auto* b=mUnit->mBuilder) b->SetBuildPosition(u->WorldPose(-1).position);
        mUnit->mUnitVariable.mUnknown20|=capturing;
        break;
    case Ready:
        if (mUnit->mBuilder && !mUnit->mBuilder->ArmReady()) return 1;
        if (u) {
            const auto& econ=u->GetUnitBlueprint()->mEconomy;
            float ticks=econ.mBuildTime*econ.mCaptureTimeMult*10;
            mRequired=Truncate(ticks<1 ? 1:ticks);
        }
        SetActive(true);
        break;
    case Capture:
        if (!u) return kTaskDone;
        if (!AdvanceCapture(*this,*u)) return 1;
        break;
    case Complete:
        CompleteCapture(*this,*e);
        return kTaskDone;
    default: return kTaskDone;
    }
    ++mUnknown24;
    return kTaskAgain;
}

CCommandTask* CommandTaskFactory::Sacrifice(CCommandTask& parent,const SCommandTarget& t) {
    if (auto* e=t.mEntity.Get()) return new CUnitSacrificeCaptureTask(parent,*e);
    parent.mResult=AIRESULT_Fail;
    return nullptr;
}

CUnitSacrificeCaptureTask::CUnitSacrificeCaptureTask(CCommandTask& parent,Entity& target)
    : CCommandTask(parent),mTarget(&target) {
    BeginCapture(*this,target);
}

CUnitSacrificeCaptureTask::~CUnitSacrificeCaptureTask() {
    if (!mUnit) return;
    EndCapture(*this);
    // Teardown checks the state even when Execute has already reported a
    // result. Interrupting a task in its final state still consumes the unit.
    if (mResultOut) *mResultOut=mUnknown24==Complete ? AIRESULT_Success:AIRESULT_Fail;
    if (mUnknown24==Complete) MarkDestroyed(*mUnit);
}

void CUnitSacrificeCaptureTask::OnEvent(ECommandEvent) { Retarget(*this); }
void CUnitSacrificeCaptureTask::SetActive(bool active) { SetCaptureActive(*this,active); }

int CUnitSacrificeCaptureTask::Execute() {
    auto* e=mTarget.Get();
    auto* u=e ? e->AsUnit():nullptr;
    if (!e || (u && !u->GetAttributes().mUnknownB5)) {
        CallEntityMethod(*mUnit,"OnStopCapture",mUnit);
        if (mResultOut) *mResultOut=AIRESULT_Success;
        return kTaskDone;
    }
    auto fail=[this]() {
        if (mResultOut) *mResultOut=AIRESULT_Fail;
        return kTaskDone;
    };
    if (!e->mArmy || e->mVariable.mLayer==LAYER_Air ||
        mUnit->mArmy->AllianceTo(e->mArmy)==ALLIANCE_Ally) return fail();

    auto p=e->mVariable.mTransform28.position;
    auto delta=p-mUnit->GetPosition();
    auto& fp=*e->GetFootprint();
    float radius=float(std::max(fp.mSizeX,fp.mSizeZ)>>1);
    float distance=float(draw::Sqrt(delta.x*delta.x+delta.z*delta.z))-radius;
    if (u && u->HasState(UNITSTATE_BeingCaptured)) {
        if (distance>mRange*2 || !mUnit->HasState(UNITSTATE_Capturing)) return fail();
        if (mUnknown24==InRange || mUnknown24==Ready) return kTaskDone;
    }
    switch (mUnknown24) {
    case Approach:
        if (distance>mRange) CreateMoveWithinTask(*this,p,mRange+radius);
        break;
    case InRange:
        if (distance>mRange*2) return fail();
        if (auto* blip=e->AsBlip()) {
            u=blip->mSource.Get();
            mTarget.Set(u);
        }
        if (!u || u->IsDead() || u->IsDestroyed()) return kTaskDone;
        if (auto* b=mUnit->mBuilder) b->SetBuildPosition(u->WorldPose(-1).position);
        mUnit->mUnitVariable.mUnknown20|=capturing;
        break;
    case Ready:
        if (mUnit->mBuilder && !mUnit->mBuilder->ArmReady()) return 1;
        if (u) {
            const auto& econ=u->GetUnitBlueprint()->mEconomy;
            float ticks=econ.mBuildTime*econ.mSacrificeCaptureTimeMult*10;
            mRequired=Truncate(ticks<1 ? 1:ticks);
        }
        SetActive(true);
        break;
    case Capture:
        if (!u) return kTaskDone;
        if (!AdvanceCapture(*this,*u)) return 1;
        break;
    case Complete:
        CompleteCapture(*this,*e);
        return kTaskDone;
    default: return kTaskDone;
    }
    ++mUnknown24;
    return kTaskAgain;
}
} // namespace Moho
