#include "AiAttackerImpl.h"
#include "EntityScript.h"
#include "GameRules.h"
#include "Unit.h"
#include "WeaponBlueprint.h"

namespace Moho {
UnitWeapon::UnitWeapon(CAiAttackerImpl& attacker,const RWeaponBlueprint& bp,int slot) {
    InitializeAim(*attacker.Owner(),bp,nullptr,slot);
    mAttacker=&attacker;
    mTargetRestrictDisallow.mHelper.mRules=mSim->mRules;
    mTargetRestrictOnlyAllow.mHelper.mRules=mSim->mRules;
    if (!bp.mProjectileId.mName.empty())
        mProjectile=mSim->mRules->FindProjectile(RResId(bp.mProjectileId.mName.c_str()));

    mTask=std::make_unique<CFireWeaponTask>(*this);
    attacker.Stage().NewThread(mTask.get(),false);
    InitializeScript();
    ClearBlacklist();
    mFlags7C=unsigned(bp.mFireTargetLayerCaps.Get(mUnit->mVariable.mLayer));
    mUnit->mUnknown9B2=true;
    ResetTargetPriorities();
    // The script sees the initial priorities and layer mask, before the
    // restrictions are parsed and the manual firing thread goes to sleep.
    CallEntityMethod(*this,"OnCreate");
    if (!bp.mTargetRestrictDisallow.empty()) {
        mTargetRestrictDisallow=mSim->mRules->ParseCategory(bp.mTargetRestrictDisallow.c_str());
        mUnit->mUnknown9B2=true;
    }
    if (!bp.mTargetRestrictOnlyAllow.empty()) {
        mTargetRestrictOnlyAllow=mSim->mRules->ParseCategory(bp.mTargetRestrictOnlyAllow.c_str());
        mUnit->mUnknown9B2=true;
    }
    if (bp.mManualFire) mTask->mThread->StartWaiting();
}

// 0x6948b0. A firing thread has already been created by UnitWeapon.
// The attacker owns each task, while the stage owns its thread.
UnitWeapon* CAiAttackerImpl::AddWeapon(const RWeaponBlueprint& bp) {
    auto created=std::make_unique<UnitWeapon>(*this,bp,int(mWeapons.size()));
    auto* weapon=created.get();
    mWeapons.push_back(std::move(created));
    try {
        auto task=std::make_unique<CAcquireTargetTask>(this,weapon);
        auto* thread=mStage.NewThread(task.get(),false);
        mTargetTasks.push_back(std::move(task));
        if (weapon->IsManual() || bp.mInitiallyDisabled) thread->StartWaiting();
    } catch (...) {
        mWeapons.pop_back();
        throw;
    }
    if (bp.mIsMelee) mMelee=true;
    mUnit->mUnknown9B2=true;
    return weapon;
}
} // namespace Moho
