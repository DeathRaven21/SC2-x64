#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishGlobalUtility.h"
#include "AiSkirmishItem.h"
#include "AiSkirmishStrategicManager.h"
#include "AiMarker.h"
#include "BoundsTree.h"
#include "CAiBrain.h"
#include "CommandQueue.h"
#include "IssueCommand.h"
#include "PlatoonTask.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"

namespace Moho {
namespace {
AiSkirmishStrategicManager& Strategy(CAiBrain* brain) {
    if (brain) {
        if (auto* manager=brain->GetStrategicManager()) return *manager;
    }
    throw std::logic_error("unbound strategic manager");
}
AiSkirmishGlobalUtility& Utility(const Unit& unit) {
    if (!unit.mSim || !unit.mSim->mSkirmish) throw std::logic_error("unbound skirmish utility");
    return *unit.mSim->mSkirmish;
}
AiSkirmishItem* Choose(AiSkirmishManager& manager,Unit& unit) {
    auto* army=Strategy(manager.mBrain).mBrain->mArmy;
    float cap=army->UnitCap();
    return army->UnitCapUsed()/cap < 1.f ? manager.Pick(unit):nullptr;
}
} // namespace

CPlatoon& AiSkirmishManager::StartSupport(Unit& unit) {
    UnitSet one;
    one.Insert(&unit);
    auto* army=mBrain->mArmy;
    auto* platoon=army->MakePlatoon("","");
    army->RemoveFromPlatoon(unit);
    auto* squad=platoon->GetSquad(SQUADCLASS_Support);
    if (!squad) squad=&platoon->AddSquad(SQUADCLASS_Support,"");
    squad->Add(*platoon,one);
    platoon->mSkirmishBase=Strategy(mBrain).FindBase(mBaseName.c_str());
    return *platoon;
}

void AiSkirmishManager::Wait(Unit& unit) {
    StartSupport(unit).mController->Select(ESKIRMISHPLATOONTASK_Wait);
}

void AiEngineerSkirmishManager::Assign(Unit& unit) {
    if (auto* item=Choose(*this,unit)) {
        item->AddInstance();
        unit.mSkirmishItem=item;
        item->Apply(unit,*mBrain);
        return;
    }
    if (!unit.mSkirmishBase) throw std::logic_error("idle engineer has no base");
    const auto& base=unit.mSkirmishBase->mPosition;
    const auto& position=unit.GetPosition();
    float x=position.x-base.x,z=position.z-base.z;
    if (x*x+z*z>10000.f) {
        auto* sim=unit.mSim;
        if (!sim || !sim->mGraphs) throw std::logic_error("unbound rally point markers");
        auto rally=sim->mGraphs->Nearest("RallyPoint",base);
        UnitSet one;
        one.Insert(&unit);
        SUnitCommand move(UNITCOMMAND_Move);
        move.mTarget={STITARGET_Position,{0xf0000000u},draw::CompareVectorBytes(rally,{}) ? rally:base};
        UNIT_IssueCommand(*sim,move,one,false,UNIT_CanIssueCommand);
    }
    Wait(unit);
}

void AiFactorySkirmishManager::Assign(Unit& unit) {
    if (auto* item=Choose(*this,unit)) {
        auto& platoon=StartSupport(unit);
        platoon.mController->Select(ESKIRMISHPLATOONTASK_FactoryBuild);
        platoon.mItem=item;
        unit.mSkirmishItem=item;
        item->Apply(unit,*mBrain);
        // Factories account for instances after issuing the order.
        item->AddInstance();
    } else Wait(unit);
}

void AiFactorySkirmishManager::CheckFactories() {
    auto* pool=mBrain->mArmy->FindPlatoon("ArmyPool");
    for (auto* entity:mUnits.mMembers) {
        auto& u=*static_cast<Unit*>(entity);
        if (u.mCommandQueue && u.mCommandQueue->Front()) continue;
        ESquadClass squad;
        auto* platoon=u.mArmy->FindPlatoon(u,squad);
        if (!platoon) continue;
        if (platoon!=pool) {
            auto plan=platoon->mController->mType;
            if (plan==ESKIRMISHPLATOONTASK_Wait ||
                (plan==ESKIRMISHPLATOONTASK_FactoryBuild && platoon->mItem)) continue;
        }
        if (Utility(u).Schedule(u)) Assign(u);
    }
}

void AiSkirmishBase::Assign(Unit& unit) {
    auto& s=*mState;
    if (s.mEngineers->IsEngineer(unit)) s.mEngineers->Assign(unit);
    if (s.mFactories->IsFactory(unit)) s.mFactories->Assign(unit);
}

void AiSkirmishBase::CheckFactories() {
    mState->mFactories->CheckFactories();
}

void AiSkirmishBase::UnitIdle(Unit& unit) {
    auto* platoon=unit.mPlatoon;
    if (platoon && platoon->mFlag132) return;
    if (unit.mSkirmishItem) unit.mSkirmishItem->RemoveInstance();
    unit.mSkirmishItem=nullptr;
    bool engineer=mState->mEngineers->Contains(unit);
    if (mState->mFactories->Contains(unit)) {
        if (platoon) platoon->mItem=nullptr;
    } else if (!engineer) return;
    if (Utility(unit).Schedule(unit)) Assign(unit);
}
} // namespace Moho
