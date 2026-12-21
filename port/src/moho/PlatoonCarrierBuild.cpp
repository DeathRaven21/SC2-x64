#include "PlatoonCarrierBuild.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishItem.h"
#include "AiSkirmishStrategicManager.h"
#include "AiTransport.h"
#include "CAiBrain.h"
#include "IssueCommand.h"
#include "GameRules.h"
#include "Sim.h"
#include "Platoon.h"
#include "SimArmy.h"
#include "Unit.h"

namespace Moho {
void StartPlatoonCarriers(PlatoonTask& parent,Sim& sim) {
    UnitSet carriers;
    auto category=sim.mRules->LookupCategory("CARRIER");
    parent.mPlatoon->Select(SQUADCLASS_Attack,category,100,carriers);
    for (auto* entity:carriers.mMembers) {
        auto* unit=static_cast<Unit*>(entity);
        if (unit && !unit->IsDead()) new PlatoonCarrierBuildTask(parent,unit);
    }
}

PlatoonCarrierBuildTask::PlatoonCarrierBuildTask(PlatoonTask& parent,Unit* carrier)
    : PlatoonTask(&parent) {
    mCarrier.Set(carrier);
}

int PlatoonCarrierBuildTask::Execute() {
    auto* unit=mCarrier.Get();
    if (!unit || unit->IsDead()) return kTaskDone;
    if (mPhase==0) {
        const auto cargo=unit->mTransport->Stored();
        auto count=cargo.mMembers.size();
        auto* brain=unit->mArmy->GetBrain();
        float cap=float(brain->GetStrategicManager()->UnitCapRatio());
        const auto& health=unit->mVariable.mUnknown1C;
        if (count>=8 || (count && (cap>.95f || health[0]/health[1]<=.5f))) {
            ++mPhase;
            return kTaskAgain;
        }
        if (!unit->mSkirmishItem && !unit->HasState(5) && unit->mSkirmishBase && cap<1.f) {
            auto& factories=*unit->mSkirmishBase->mState->mFactories;
            if (auto* item=factories.Pick(*unit)) {
                unit->mSkirmishItem=item;
                item->AddInstance();
                item->Apply(*unit,*brain);
            }
        }
    } else if (mPhase==1) {
        UnitSet selected;
        selected.Insert(unit);
        auto position=unit->GetPosition();
        mCargo=unit->mTransport->Stored();
        SUnitCommand order(UNITCOMMAND_TransportUnloadUnits);
        order.mTarget={STITARGET_Position,{0xf0000000u},position};
        UNIT_IssueAlternateCommand(*mSim,order,selected,false,UNIT_CanIssueCommand);
        ++mPhase;
        return 3;
    } else if (mPhase==2) {
        auto* group=unit->mArmy->MakePlatoon("","");
        group->mArmy->RemoveFromPlatoon(mCargo);
        if (!group->GetSquad(SQUADCLASS_Attack)) group->AddSquad(SQUADCLASS_Attack,"");
        group->Assign(mCargo,SQUADCLASS_Attack);
        group->mController->Select(ESKIRMISHPLATOONTASK_NeuralAirAttack);
    }
    return kTaskDone;
}
} // namespace Moho
