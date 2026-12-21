#include "CommandCapture.h"
#include "AiBuilder.h"
#include "AiNavigator.h"
#include "CommandMove.h"
#include "CommandQueue.h"
#include "CommandTaskFactory.h"
#include "DrawMath.h"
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
} // namespace

CCommandTask* CommandTaskFactory::Capture(CCommandTask& parent,const SCommandTarget& t) {
    if (auto* e=t.mEntity.Get()) return new CUnitCaptureTask(parent,*e);
    parent.mResult=AIRESULT_Fail;
    return nullptr;
}

CUnitCaptureTask::CUnitCaptureTask(CCommandTask& parent,Entity& target)
    : CCommandTask(parent),mTarget(&target) {
    mUnit->SetBuildTarget(SCommandTarget(&target).Resolve());
    mUnit->SetAttackTarget(target.AsBlip());
    mCommand=mUnit->mCommandQueue->Front();
    mCommand->Subscribe(*this);
    mRange=mUnit->GetAttributes().mValues[19];
}

float& CUnitCaptureTask::Fraction() { return mUnit->mUnitVariable.mUnknown2C[3]; }

CUnitCaptureTask::~CUnitCaptureTask() {
    if (!mUnit) return;
    Unsubscribe();
    mUnit->SetBuildTarget(nullptr);
    mUnit->SetAttackTarget(nullptr);
    mUnit->mUnitVariable.mUnknown20&=~capturing;
    Fraction()=0;
    SetActive(false);
    if (auto* b=mUnit->mBuilder) b->SetBuildPosition({});
    ReleaseCommandArea(*mUnit);
}

void CUnitCaptureTask::OnEvent(ECommandEvent) {
    SetActive(false);
    auto& order=mCommand->mTarget;
    mTarget.Set(order.Resolve());
    mUnit->SetBuildTarget(mTarget.Get());
    auto* e=order.mEntity.Get();
    mUnit->SetAttackTarget(e ? e->AsBlip():nullptr);
    Fraction()=0;
    // The original only resets the displayed fraction. It keeps the work counter.
    mUnknown24=Approach;
    if (mThread) {
        mThread->mPending=0;
        if (mThread->mWaiting) mThread->StopWaiting();
    }
}

bool CUnitCaptureTask::OverCap() const {
    auto& army=*mUnit->mArmy;
    if (army.IgnoreUnitCap()) return false;
    auto* e=mTarget.Get();
    auto* u=e ? e->AsUnit():nullptr;
    if (!u) return false;
    float used=army.UnitCapUsed()+u->GetUnitBlueprint()->mGeneral.mCapCost;
    return used>army.UnitCap();
}

void CUnitCaptureTask::SetActive(bool active) {
    if (active==mActive) return;
    mActive=active;
    auto* e=mTarget.Get();
    auto* u=e ? e->AsUnit():nullptr;
    if (!u) return;
    auto rate=mUnit->GetUnitBlueprint()->mEconomy.mCaptureRate;
    if (active) {
        u->mUnitVariable.mUnknown20|=beingCaptured;
        u->mCaptureRate+=rate;
        CallEntityMethod(*u,"OnStartBeingCaptured",mUnit);
        CallEntityMethod(*mUnit,"OnStartCapture",mTarget.Get());
    } else if (!u->IsDead() && !u->IsDestroyed()) {
        if (u->mCaptureRate>0) u->mCaptureRate-=rate;
        if (u->HasState(UNITSTATE_BeingCaptured) && !Truncate(u->mCaptureRate))
            u->mUnitVariable.mUnknown20&=~beingCaptured;
        CallEntityMethod(*u,"OnFailedBeingCaptured",mUnit);
        CallEntityMethod(*mUnit,"OnFailedCapture",mTarget.Get());
    }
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
        mProgress=int(unsigned(mProgress)+unsigned(Truncate(u->mCaptureRate)));
        Fraction()=std::min(1.f,float(mProgress)/float(mRequired));
        if (mProgress<mRequired) return 1;
        break;
    case Complete:
        CallEntityMethod(*mUnit,"OnStopCapture",e);
        if (auto* target=mTarget.Get()) CallEntityMethod(*target,"OnStopBeingCaptured",mUnit);
        if (auto* target=mTarget.Get()) CallEntityMethod(*target,"OnCaptured",mUnit);
        return kTaskDone;
    default: return kTaskDone;
    }
    ++mUnknown24;
    return kTaskAgain;
}
} // namespace Moho
