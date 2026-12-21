#include "FireWeaponTask.h"
#include "AiAttacker.h"
#include "GridLine.h"
#include "EntityScript.h"
#include "InstanceCounter.h"
#include "Unit.h"
#include "UnitWeapon.h"
#include "WeaponBlueprint.h"

namespace Moho {
namespace {
InstanceCounter firing{"class Moho::CFireWeaponTask"};
}
int CFireWeaponTask::InstanceCount() { return firing.Update(0); }
CFireWeaponTask::CFireWeaponTask() : CTask(nullptr) { firing.Update(1); }
CFireWeaponTask::CFireWeaponTask(UnitWeapon& w)
    : CTask(nullptr),mUnit(w.mUnit),mWeapon(&w) { firing.Update(1); }
CFireWeaponTask::~CFireWeaponTask() { firing.Update(-1); }

int CFireWeaponTask::Execute() {
    if (mTicks) {
        mTicks=int(unsigned(mTicks)-1);
        if (mTicks) return 1;
    }
    if (!mWeapon->mEnabled) return kTaskWait;
    const auto mode=mUnit->GetAttributes().mFireState;
    const auto& target=mWeapon->mTarget;
    if (mode==FIRESTATE_HoldFire || !target.IsValid() || !mWeapon->CanTarget(target) ||
        !mWeapon->CanFireAt(target) || !mWeapon->HasAmmo() || mWeapon->RangeCheck(target) ||
        (mode!=FIRESTATE_HoldGround && !mWeapon->mTrajectoryClear)) return 1;

    auto* destroyed=mDestroyed;
    ScopedWeakPtr<CScriptObject> alive(mWeapon);
    mWeapon->Fire();
    if ((!destroyed || !*destroyed) && alive.Get())
        mTicks=RoundToInt(10.f/mWeapon->mAttributes.mRateOfFire);
    return 1;
}

float UnitWeapon::ReloadProgress() const {
    return mTask ? 1.f-float(mTask->TicksRemaining())/(10.f/mAttributes.mRateOfFire) : 1.f;
}

void UnitWeapon::SetEnabled(bool enabled) {
    mEnabled=enabled;
    ScopedWeakPtr<CScriptObject> alive(this);
    CallEntityMethod(*this,"OnEnableWeapon",enabled);
    if (!alive.Get()) return;
    if (mTask) {
        if (enabled) mTask->Wake(0,false);
        else if (mTask->mThread) mTask->mThread->StartWaiting();
    }
    if (mAttacker && mBlueprint && !mBlueprint->mManualFire)
        mAttacker->SetTargetTaskWaiting(*this,!enabled);
    if (mUnit) mUnit->mUnknown9B2=true;
}
} // namespace Moho
