#include "PlatoonTask.h"
#include "PlatoonCommander.h"
#include "PlatoonScout.h"
#include "PlatoonGuard.h"
#include "PlatoonBombardment.h"
#include "PlatoonSilo.h"
#include "PlatoonStructure.h"
#include "PlatoonNanite.h"
#include "PlatoonNUC.h"
#include "PlatoonHunt.h"
#include "PlatoonTransportAttack.h"
#include "PlatoonAirAttack.h"
#include "PlatoonLandAttack.h"
#include "PlatoonNavalAttack.h"
#include "PlatoonNeuralAir.h"
#include "PlatoonNeuralSurface.h"
#include "PlatoonEngineer.h"
#include "PlatoonEngineerExpansion.h"
#include "PlatoonEngineerReclaim.h"
#include "PlatoonEngineerSupport.h"
#include "PlatoonTeleport.h"
#include "CAiBrain.h"
#include "CommandNavigation.h"
#include "InstanceCounter.h"
#include "Platoon.h"
#include "SimArmy.h"
#include "Unit.h"
#include "gpg/Log.h"
#include <climits>
#include <stdexcept>

namespace Moho {
namespace {
InstanceCounter tasks{"class Moho::PlatoonTask"};
}

PlatoonTask::PlatoonTask() : CTask(nullptr) { tasks.Update(1); }
PlatoonTask::PlatoonTask(CPlatoon& owner) : CTask(nullptr),mPlatoon(&owner),mSim(owner.mSim) {
    tasks.Update(1);
}
PlatoonTask::PlatoonTask(PlatoonTask* parent)
    : CTask(parent->mThread),mPlatoon(parent->mPlatoon),mSim(parent->mSim),
      mParentResult(&parent->mResult) {
    tasks.Update(1);
    *mParentResult={};
}
PlatoonTask::~PlatoonTask() {
    mCommands.clear();
    tasks.Update(-1);
}
int PlatoonTask::InstanceCount() { return tasks.Update(0); }
void PlatoonTask::PruneCommands() {
    // 0x900645 resets the cursor to begin, then advances before testing
    // again. Two expired entries at the front leave one until the next poll.
    for (auto it=mCommands.begin();it!=mCommands.end();++it) {
        if (it->Get()) continue;
        mCommands.erase(it);
        if (mCommands.empty()) break;
        it=mCommands.begin();
    }
}

RootPlatoonTask::RootPlatoonTask(CPlatoon& owner,PlatoonTaskFactory* factory)
    : PlatoonTask(owner),mFactory(factory) {
    auto* brain=owner.mArmy ? owner.mArmy->GetBrain():nullptr;
    if (!brain || !brain->mTaskStages[5]) throw std::logic_error("platoon has no AI task stage");
    brain->mTaskStages[5]->NewThread(this,false);
}
RootPlatoonTask::~RootPlatoonTask() {
    if (mThread) mThread->RemoveAllTasks();
}

int RootPlatoonTask::Execute() {
    if (mPhase==1) {
        mType=NoPlatoonTask;
        mThread->StartWaiting();
        mPhase=0;
        return kTaskAgain;
    }
    if (mPhase!=0) return kTaskAgain;
    switch (mType) {
    case ESKIRMISHPLATOONTASK_FactoryBuild:
        mThread->StartWaiting();
        break;
    case ESKIRMISHPLATOONTASK_Wait:
        new PlatoonWaitTask(*this);                                           // attached to mThread
        break;
    case NoPlatoonTask:
        break;
    default:
        if (mType<0 || mType>NoPlatoonTask) {
            gpg::LOG_Printf("*AI DEBUG: Unknown TaskType!");
            break;
        }
        if (mFactory) {
            mFactory->Start(*this,mType==ESKIRMISHPLATOONTASK_NeuralBomberAttack
                ? ESKIRMISHPLATOONTASK_NeuralAirAttack:mType);
            break;
        }
        switch (mType) {
        case ESKIRMISHPLATOONTASK_Commander:
            new PlatoonCommanderTask(*this);                                 // 0x8c93e0
            break;
        case ESKIRMISHPLATOONTASK_CommanderHead:
            new PlatoonCommanderHeadTask(*this);                             // 0x8c9d70
            break;
        case ESKIRMISHPLATOONTASK_TransportAttack:
            new PlatoonTransportAttackTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_Hunt:
            new PlatoonHuntTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_NavalHunt:
            new PlatoonNavalHuntTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_NavalAttack:
            new PlatoonNavalAttackTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_AirAttack:
            new PlatoonAirAttackTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_LandAttack:
            new PlatoonLandAttackTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_NUCAttack:
            new PlatoonNUCTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_RogueNanite:
            new PlatoonRogueNaniteTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_UnitMagnet:
            new PlatoonMagnetTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_Aegis:
            new PlatoonAegisTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_MassFab:
            new PlatoonMassFabTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_Illuminator:
            new PlatoonIlluminatorTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_Nuke:
            new PlatoonNukeTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_ShieldMelter:
            new PlatoonShieldMelterTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_AntiNuke:
            new PlatoonAntiNukeTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_Artillery:
            new PlatoonArtilleryTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_TML:
            new PlatoonTMLTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_LandGuardExpansion:
            new PlatoonExpansionGuardTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_AirGuardBase:
            new PlatoonAirGuardBaseTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_LandGuardBase:
            new PlatoonLandGuardBaseTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_NavalGuardBase:
            new PlatoonNavalGuardBaseTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_NeuralLandAttack:
            new PlatoonNeuralLandAttackTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_NeuralNavalAttack:
            new PlatoonNeuralNavalAttackTask(*this);
            break;
        case ESKIRMISHPLATOONTASK_NeuralAirAttack:
        case ESKIRMISHPLATOONTASK_NeuralBomberAttack:
            new PlatoonNeuralAirTask(*this);                                 // 0x8e9530
            break;
        case ESKIRMISHPLATOONTASK_AirScout:
            new PlatoonAirScoutTask(*this);                                  // 0x8d53d0
            break;
        case ESKIRMISHPLATOONTASK_LandScout:
            new PlatoonLandScoutTask(*this);                                 // 0x8d5f60
            break;
        case ESKIRMISHPLATOONTASK_EngineerBuild:
            new PlatoonEngineerBuildTask(*this);                              // 0x8cd630
            break;
        case ESKIRMISHPLATOONTASK_EngineerPatrol:
            new PlatoonEngineerPatrolTask(*this);                             // 0x8cfe10
            break;
        case ESKIRMISHPLATOONTASK_EngineerRepairUnfinished:
            new PlatoonEngineerRepairUnfinishedTask(*this);                   // 0x8d2ed0
            break;
        case ESKIRMISHPLATOONTASK_EngineerExpansionBase:
            new PlatoonEngineerExpansionBaseTask(*this);                      // 0x8ceed0
            break;
        case ESKIRMISHPLATOONTASK_EngineerReclaim:
            new PlatoonEngineerReclaimTask(*this);                            // 0x8d0870
            break;
        case ESKIRMISHPLATOONTASK_EngineerAssist:
            new PlatoonEngineerAssistTask(*this);                             // 0x8cb470
            break;
        case ESKIRMISHPLATOONTASK_TeleporterReset:
            new PlatoonTeleporterResetTask(*this);                            // 0x905a40
            break;
        default:
            throw std::logic_error("no factory for the selected platoon task");
        }
        break;
    }
    ++mPhase;
    return kTaskAgain;
}

void RootPlatoonTask::Select(ESkirmishPlatoonTaskType type) {
    mType=type;
    Wake(0,true);
}
void RootPlatoonTask::Resume() {
    if (mThread && mThread->mWaiting) Wake(0,false);
}

int PlatoonWaitTask::Execute() {
    if (!mPhase) {
        mPhase=1;
        float ticks=mSeconds*10.f;
        return ticks>=-0x1p31f && ticks<0x1p31f ? int(ticks):INT_MIN;
    }
    if (mPhase!=1) return 1;
    auto units=mPlatoon->Units();
    for (auto* e:units.mMembers) {
        auto& unit=*static_cast<Unit*>(e);
        if (unit.mSkirmishBase) unit.mSkirmishBase->UnitIdle(unit);           // 0x91f130
    }
    return kTaskDone;
}
} // namespace Moho
