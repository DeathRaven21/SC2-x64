#include "Unit.h"
#include "AiBuilder.h"
#include "CommandCosts.h"
#include "EconomyEvent.h"
#include "EntityScript.h"
#include "InfluenceMap.h"
#include "NavigationAgent.h"
#include "SimArmy.h"
#include "SimLog.h"
#include "UnitBlueprint.h"
#include "UnitContacts.h"
#include "UnitMotion.h"

namespace Moho {
int Unit::Update() {
    if (!mSim) return kTaskWait;
    SIM_Log(*mSim,"0x%08x's motion tick. agent[%d]\n",GetId().value,
            mNavigationAgent ? int(mNavigationAgent->mAgentId):-1);
    if (unsigned(mSim->mTick)%10==0 && mArmy) {
        if (auto* influence=mArmy->GetInfluenceMap())
            influence->Refresh(GetId(),GetPosition(),*GetUnitBlueprint());
    }
    if (mSiloBuild) mSiloBuild->Tick();
    UpdateSpeed();
    auto& remaining=mUnitVariable.mUnknown04[2];
    if (remaining>0 && !--remaining) {
        if (mNavigationAgent && mUnitVariable.mPathMove!=PMT_Air)
            mNavigationAgent->mSteering.mFlags21&=~1u;
        CallEntityMethod(*this,"OnStunned",false);
        mVariable.mUnknown116=true;
    }

    int delay=mUnitMotion ? mUnitMotion->UpdateFromAgent():1;
    TickUnitEconomyEvents(*this);
    if (mActor) mActor->Update(mPendingCoords);
    mUnitVariable.mFlags68[2]=mParent.Get()!=nullptr;
    auto& hp=mVariable.mUnknown1C;
    if (!IsBeingBuilt() && hp[0]<hp[1]) {
        float regen=GetAttributes().mValues[24];
        if (regen>0) AdjustHealth(this,regen*.1f);
    }
    UpdateUnitEconomy(*this);
    if (mBuilder) mBuilder->Prune();
    if (mUnitMotion && !mUnknown9AF && mNavigationAgent &&
        (mNavigationAgent->mPositionFlags&2)) NotifyUnitContacts(*this);
    return delay;
}
} // namespace Moho
