#include "AiSkirmishItem.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishStrategicManager.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "PlatoonTask.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SkirmishBlueprint.h"
#include "gpg/Log.h"

namespace Moho {
void AiSkirmishItem::Form(CAiBrain& brain) {                                  // 0x949460
    if (mActions) return mActions->Form(brain);
    auto* spec=dynamic_cast<const RAiSkirmishFormBlueprint*>(mBlueprint);
    if (!spec) return;                                                        // 0x947760
    auto& army=*brain.mArmy;
    auto* pool=army.FindPlatoon("ArmyPool");
    auto* manager=brain.GetStrategicManager();
    if (!manager) throw std::logic_error("missing skirmish formation manager");
    auto* base=manager->FindBase(mBaseName.c_str());
    if (pool && !base) throw std::logic_error("missing skirmish formation base");
    const auto* pattern=spec->mPlatoonTemplate.c_str();
    int number=int(army.mConstant.mIndex+1);
    if (!pool || !pool->CanForm(pattern,base->mPosition,base->mState->mRadius)) {
        if (spec->mAnnounceFail)
            gpg::LOG_Printf("*AI LOG: Brain %i: Could not form platoon - FormTask - %s",
                            number,spec->mBlueprintId.c_str());
        return;
    }
    auto& sim=*brain.mSim;
    if (spec->mAnnounceItem)
        gpg::LOG_Printf("*AI LOG: Brain %i: Current Tick %i: Performing Form Task - %s",
                        number,int(sim.mTick),spec->mBlueprintId.c_str());
    // The original queries the pattern once more before the scripted
    // constructor, in addition to the checks and actual squad transfers.
    sim.mRules->FindPlatoon(RResId(pattern));
    auto* platoon=army.MakePlatoon(pattern,"");
    pool->FormInto(*platoon,pattern,base->mPosition,base->mState->mRadius);
    platoon->mItem=this;
    platoon->mSkirmishBase=base;
    platoon->mFlag12C=true;
    AddInstance();
    auto type=spec->mPlatoonBehavior;
    if (manager->mUseAlternateBehaviors && spec->mAlternatePlatoonBehavior!=NoPlatoonTask) {
        gpg::LOG_Printf("*AI LOG: Brain %i: Current Tick %i: Using alternate behavior for form task",
                        number,int(sim.mTick));
        type=spec->mAlternatePlatoonBehavior;
    }
    platoon->SetTaskType(type);
    platoon->mFlag12F=true;
    ++mStarts;
}
} // namespace Moho
