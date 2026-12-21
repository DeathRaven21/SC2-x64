#include "SimFrame.h"
#include "SimChecksum.h"
#include "AiReconDB.h"
#include "CommandDB.h"
#include "Entity.h"
#include "EntityDB.h"
#include "ResearchDB.h"
#include "ResearchFrameVector.h"
#include "SimArmy.h"
#include "SimEconomy.h"
#include "StatValues.h"
#include <mutex>

namespace Moho {
namespace {
void PublishArmies(Sim& sim,SimFrame& out,bool first) {
    const auto n=sim.mArmies.size();
    if (first) {                                                              // 0x87a8df
        out.mNewArmies.resize(n);
        out.mResearchDefinitions.resize(n);
        for (std::size_t i=0;i<n;++i) {
            auto& army=*sim.mArmies[i];
            out.mNewArmies[i]=army.mConstant;
            auto& defs=out.mResearchDefinitions[i];
            for (auto& [id,tech]:army.mResearch)
                defs.emplace(id,STIResearchInfo{tech.mName,tech.mFlags});
        }
    }
    for (auto* army:sim.mArmies) {                                            // 0x80ebe0
        auto& data=army->mVariable;
        auto& economy=*army->GetEconomy();
        data.mEconomy=economy.mTotals;
        data.mUnknown54=economy.mSharing;
        out.mUpdates.mArmies.emplace_back(data);
    }
    ResizeResearchChanges(out.mResearchChanges,n);
    for (std::size_t i=0;i<n;++i)
        sim.mArmies[i]->SwapResearchChanges(out.mResearchChanges[i]);
}

void PublishEntities(Sim& sim,SimFrame& out,bool force) {
    unsigned count=0;
    if (force) {                                                              // 0x87ab3a
        for (auto& [id,e]:sim.mEntities->Entries()) {
            PublishEntity(out,*e);
            ++count;
        }
    } else {                                                                  // 0x87abae
        // Publication can unlink this record and enqueue a unit's blip.
        // The original reads the successor before dispatching each entity.
        auto* node=sim.mDirty.mNext;
        while (node!=&sim.mDirty) {
            auto* entity=static_cast<Entity::DirtyLink*>(node)->entity;
            node=node->mNext;
            PublishEntity(out,*entity);
            ++count;
        }
    }
    auto& stats=EngineStats::Get();
    std::unique_lock lock(stats.mMutex);
    bool created=false;
    auto* item=stats.FindUnlocked("Sync_Entity_Count",true,&created);
    if (created) item->SetType(STAT_TYPE_INT);
    SetStatMode(*item,STAT_PULSE_TICK);
    SetStatValue(*item,int(count));
}
} // namespace

SimFrame SimFramePublisher::Publish(bool force) {
    auto& sim=mSim;
    auto& state=SIM_Control(sim);
    SimFrame frame;
    frame.mUpdates.Reserve(mCounts);                                          // 0x87a6bd
    frame.mRequestState=sim.mRequestState;
    frame.mBetsEnabled=state.betsEnabled;
    if (sim.mRequestState) {
        frame.mRequestSource=sim.mRequestSource;
        frame.mRounds=state.rounds;
        frame.mRequestTarget=sim.mRequestTarget;
    }
    frame.mBeat=sim.mBeat;
    frame.mFocusArmy=sim.mFocusArmy;
    frame.mTick=sim.mTick;
    frame.mTickComplete=sim.mTickComplete;
    if (!sim.mArmies.empty()) {                                                // 0x87b1df
        auto* recon=sim.mArmies.front()->GetRecon();
        frame.mFogOfWar=recon && recon->FogOfWar();
    }
    frame.mUpdates.mSounds.swap(sim.mSounds);
    frame.mWorldParticles=std::move(state.mWorldParticles);
    if (state.decals) state.decals->Exchange(frame.mAddedDecals,frame.mRemovedDecals);
    frame.mCameraShakes.swap(state.mCameraShakes);
    frame.mRects.swap(state.mFrameRects);                                      // 0x87a8ae
    frame.mNewLights.swap(sim.mNewLights);
    frame.mRemovedLights.swap(sim.mRemovedLights);

    PublishArmies(sim,frame,!mSentArmies);
    mSentArmies=true;
    PublishEntities(sim,frame,force);

    frame.mProjectileCameras.swap(sim.mProjectileCameras);
    frame.mUnitUpgrades.swap(sim.mUnitUpgrades);                              // 0x87ac6f
    frame.mEntityPoses.swap(sim.mEntityPoses);
    // Retire objects only after all deferred hide records and poses have
    // been collected. Their IDs then enter the next allocation cycle.
    sim.mEntities->Update();                                                  // 0x87acde
    sim.mCommandManager->Update(force,frame.mUpdates);
    sim.mResearchCommands->Update(force,frame.mUpdates);
    frame.mSceneRequests.swap(sim.mSceneRequests);                            // 0x87ad05
    frame.mArmyStatsSyncRequested=sim.mArmyStatsSyncRequested;
    sim.mArmyStatsSyncRequested=false;
    frame.mEliminatedStats=state.mEliminatedStats;
    frame.mVictoryStats=state.mVictoryStats;
    frame.mStopped=sim.mStopped;                                              // 0x87b1bc
    SIM_PublishChecksum(sim);
    sim.mBeatComplete=false;
    ++sim.mBeat;
    sim.mTickComplete=false;
    sim.mStopped=sim.mOthersEjected;                                           // 0x87b664
    mCounts=frame.mUpdates.Counts();
    return frame;
}
} // namespace Moho
