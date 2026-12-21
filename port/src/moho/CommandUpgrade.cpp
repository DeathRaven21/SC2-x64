#include "CommandUpgrade.h"
#include "AiNavigator.h"
#include "BoundsTree.h"
#include "CommandTaskFactory.h"
#include "EntityRuntime.h"
#include "SimConsole.h"
#include "SimSpawn.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitLifecycle.h"
#include <stdexcept>

namespace Moho {
bool InstantBuild(Sim& sim) {
    SIM_RegisterVariables();
    auto* setting=dynamic_cast<TSimConVar<bool>*>(CSimConCommand::Find("ai_InstaBuild"));
    if (!setting) throw std::logic_error("ai_InstaBuild has the wrong type");
    return setting->Get(sim);
}

CUnitUpgradeTask::CUnitUpgradeTask(CCommandTask& parent,RUnitBlueprint& bp)
    :CCommandTask(parent),mBlueprint(&bp),mBuild(*parent.mUnit,"Upgrade") {
    auto& u=mUnit->mUnitVariable;
    u.mUnknown20|=1ll<<UNITSTATE_Upgrading;
    u.mUnknown2C[3]=0;
}

CUnitUpgradeTask::~CUnitUpgradeTask() {
    if (!mUnit) return;
    mUnit->SetBuildTarget(nullptr);
    auto& u=mUnit->mUnitVariable;
    u.mUnknown20&=~((1ll<<UNITSTATE_Upgrading)|(1ll<<UNITSTATE_NoCost));
    u.mUnknown2C[3]=0;
    auto* target=mReplacement.Get();
    if (mUnknown24==3 && target) {
        if (mUnit->mLifecycle) mUnit->mLifecycle->mFootprintMarked=false;
        target->mUnitVariable.mUnknown20&=~(1ll<<UNITSTATE_BeingUpgraded);
        mBuild.Stop(true);
        if (mResultOut) *mResultOut=AIRESULT_Success;
    } else {
        if (target) {
            target->RemovePathBlocker();
            MarkDestroyed(*target);
        }
        mUnit->AddPathBlocker();
        mBuild.Stop(false);
        u.mUnknown74={0xf0000000u};
        if (mResultOut) *mResultOut=AIRESULT_Fail;
    }
}

int CUnitUpgradeTask::Execute() {
    auto& u=mUnit->mUnitVariable;
    switch (mUnknown24) {
    case 0:
        if (mUnit->HasUnitMotion() &&
            draw::CompareVectorBytes(mUnit->GetPosition(),mUnit->mVariable.mTransform44.position) &&
            mUnit->mNavigator) {
            mUnit->mNavigator->AbortMove(true);
            return 1;
        }
        ++mUnknown24;
        [[fallthrough]];
    case 1: {
        if (u.mFlags68[3] || u.mFlags68[5]) return 10;
        u.mUnknown20|=1ll<<UNITSTATE_NoCost;
        if (!mSim->mSpawn) throw std::logic_error("unit upgrade requires a spawn service");
        SUnitCreationData data(*mUnit->mArmy,*mBlueprint,mUnit->GetPosition(),mUnit->mVariable.mLayer,
                               mUnit,InstantBuild(*mSim));
        // 0x6c3473 calls the Unit constructor directly, bypassing the army cap.
        auto* target=mSim->mSpawn->ConstructUnit(data);
        mReplacement.Set(target);
        if (!target) return -1;
        u.mUnknown74=target->GetId();
        mUnit->SetBuildTarget(target);
        auto& fire=target->GetAttributes().mFireState;
        if (fire!=u.mAttributes.mFireState) {
            fire=u.mAttributes.mFireState;
            target->mVariable.mUnknown116=true;
        }
        target->mUnitVariable.mUnknown20|=1ll<<UNITSTATE_BeingUpgraded;
        mBuild.Start(target);
        ++mUnknown24;
        [[fallthrough]];
    }
    case 2:
        if (!mBuild.HasLiveTarget()) {
            mBuild.Stop(false);
            mUnknown24=0;
            return 10;
        }
        if (!mBuild.Step()) return 1;
        ++mUnknown24;
        return -1;
    default:
        return -1;
    }
}

CCommandTask* CommandTaskFactory::Upgrade(CCommandTask& parent,RUnitBlueprint& next) {
    return new CUnitUpgradeTask(parent,next);
}
} // namespace Moho
