#include "SimFrame.h"
#include "SimDriverInput.h"
#include "SimLog.h"
#include "LuaCallObserver.h"
#include "LuaTransfer.h"
#include "ArmyStats.h"
#include "STIMap.h"
#include "SimChecksum.h"
#include "AiReconDB.h"
#include "CommandDB.h"
#include "Entity.h"
#include "EntityDB.h"
#include "ResearchDB.h"
#include "ResearchFrameVector.h"
#include "SimArmy.h"
#include "SimArmyFrameVector.h"
#include "SimEconomy.h"
#include "StatValues.h"
#include <mutex>

namespace Moho {
namespace {
void PublishArmies(Sim& sim,SimFrame& out,bool first) {
    const auto n=sim.mArmies.size();
    if (first) {                                                              // 0x87a8df
        ResizeArmyFrame(out.mNewArmies,n);
        ResizeResearchDefinitions(out.mResearchDefinitions,n);
        for (std::size_t i=0;i<n;++i) {
            auto& army=*sim.mArmies[i];
            out.mNewArmies[i]=army.mConstant;
            auto& defs=out.mResearchDefinitions[i];
            for (auto& [id,tech]:army.mResearch)
                defs.emplace(id,STIResearchInfo{tech.mName,tech.mFlags});
        }
    }
    ResizeArmyFrame(out.mUpdates.mArmies,n);                                 // 0x87aa33
    for (std::size_t i=0;i<n;++i) {                                          // 0x80ebe0
        auto* army=sim.mArmies[i];
        auto& data=army->mVariable;
        auto& economy=*army->GetEconomy();
        data.mEconomy=economy.mTotals;
        data.mUnknown54=economy.mSharing;
        out.mUpdates.mArmies[i]=data;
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

void PublishScript(Sim& sim,SimControlState& state,SimFrame& frame) {          // 0x87ad5c
    auto* L=sim.mLua;
    // During boot, standalone simulation callers can publish before the
    // script has installed its Sync table. Score requests remain independent.
    struct Restore {
        lua_State* L;
        int top;
        ~Restore() { if (L) lua_settop(L,top); }
    } restore{L,L ? lua_gettop(L):0};
    if (L) {
        lua_pushliteral(L,"Sync");
        lua_rawget(L,LUA_GLOBALSINDEX);
    }
    bool ready=L && lua_istable(L,-1);
    if (ready) {
        int source=sim.mPausedBy;
        if (source>=0 && unsigned(source)<state.players.size()) {
            lua_pushnumber(L,float(source+1));
            lua_setfield(L,-2,"PausedBy");
            lua_pushnumber(L,float(state.players[source].pauses));
            lua_setfield(L,-2,"TimeoutsRemaining");
        } else {
            lua_pushnil(L);
            lua_setfield(L,-2,"PausedBy");
            lua_pushnil(L);
            lua_setfield(L,-2,"TimeoutsRemaining");
        }
    }
    PublishArmyScores(sim,frame);                                              // 0x87adcb
    frame.mEliminatedStats=state.mEliminatedStats;
    frame.mVictoryStats=state.mVictoryStats;
    if (!ready) return;
    if (unsigned(state.mStatsArmy)<sim.mArmies.size()) {                       // 0x87aeda
        auto* stats=sim.mArmies[state.mStatsArmy]->GetStats();
        if (stats && PushStatTable(L,*stats->Root())) {
            lua_pushnumber(L,float(sim.mTick));
            lua_setfield(L,-2,"Tick");
            lua_setfield(L,-2,"__ArmyStats");
        }
    }
    auto& senders=sim.mConsole.mRequesters;
    if (!senders.empty()) {                                                    // 0x87af96
        lua_newtable(L);
        for (std::size_t i=0;i<senders.size();++i) {
            lua_pushnumber(L,float(int(senders[i]+1)));
            lua_rawseti(L,-2,int(i+1));
        }
        lua_pushboolean(L,sim.mConsole.mCheatsEnabled);
        lua_setfield(L,-2,"CheatsEnabled");
        lua_setfield(L,-2,"Cheaters");
        senders.clear();
    }
    // Serialize before the reset. Scripts may reuse or replace the old
    // table and no references to the simulation VM cross into the view.
    frame.mSync=LuaEncode(LuaObject(L,-1));                                   // 0x87b101
    lua_settop(L,restore.top);
    lua_getglobal(L,"ResetSyncTable");
    // The original ignores the status from lua_pcall. On failure it
    // continues the frame and leaves the error above the incoming stack.
    if (LuaCallback(L,0,0,"ResetSyncTable")) ++restore.top;                    // 0x87b170
}

bool ActiveHumanAlly(Sim& sim,unsigned army) {
    if (army<sim.mArmies.size() && sim.mArmies[army]) {
        for (auto* ally:sim.mArmies[army]->GetAllies())
            if (ally && !ally->mVariable.mUnknown160 && ally->IsHuman()) return true;
    }
    return false;
}

void NoteFocusArmyChanged(lua_State* L,unsigned current,unsigned previous) {     // 0x885da0
    if (!L) return;
    auto index=[](unsigned i) { return i==~0u ? -1.f:float(int(i+1)); };
    int top=lua_gettop(L);
    lua_getglobal(L,"NoteFocusArmyChanged");
    lua_pushnumber(L,index(current));
    lua_pushnumber(L,index(previous));
    LuaCallback(L,2,0,"NoteFocusArmyChanged");
    // A failed script notification still proceeds with frame publication.
    lua_settop(L,top);                                                        // 0x87a62a
}
} // namespace

SimFrame SimFramePublisher::Publish(const InputSnapshot& input) {               // 0x87a3c0
    auto& sim=mSim;
    gpg::MD5Digest digest;
    sim.mSync.Final(digest.data());
    SIM_Log(sim,"Sync start:\n  %s\n",gpg::MD5Context::Hex(digest.data()).c_str());
    unsigned previous=sim.mFocusArmy;
    input.Apply(sim);
    const unsigned current=sim.mFocusArmy;
    // When entering observer mode, retain the last viewer while an
    // allied human is still playing. Recheck it every observer frame.
    bool retain=true;
    if (int(sim.mPreviousFocusArmy)>=0 && current==~0u)
        retain=ActiveHumanAlly(sim,sim.mPreviousFocusArmy);
    bool changed=current!=previous;
    if (changed) {
        if (current!=~0u || !retain) sim.mPreviousFocusArmy=current;
        NoteFocusArmyChanged(sim.mLua,current,previous);
    }
    if (!retain && sim.mPreviousFocusArmy!=~0u && sim.mFocusArmy==~0u) {
        changed=true;
        sim.mPreviousFocusArmy=~0u;
    }
    return Publish(changed);
}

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
    PublishScript(sim,state,frame);
    if (!state.discrepancies.empty()) frame.mDiscrepancies.swap(state.discrepancies); // 0x8871d0
    frame.mPausedBy=sim.mPausedBy;                                            // 0x87b1ae
    frame.mStopped=sim.mStopped;                                              // 0x87b1bc
    if (!sim.mArmies.empty()) {                                                // 0x87b1df
        auto* recon=sim.mArmies.front()->GetRecon();
        frame.mFogOfWar=recon && recon->FogOfWar();
    }
    if (sim.mMap) frame.mHeights=sim.mMap->SharedHeights();
    auto resources=state.mFrameResources.lock();
    if (resources.get()==sim.mResources) frame.mResources=std::move(resources);
    frame.mMessages.swap(sim.mConsole.mMessages);                             // 0x87b328
    frame.mCurrentRequest=sim.mCurrentRequest;
    frame.mPendingRequest=std::move(sim.mPendingRequest);
    SIM_PublishChecksum(sim);
    sim.mBeatComplete=false;
    ++sim.mBeat;
    SIM_RotateLog(sim);                                                        // 0x87b64c
    sim.mTickComplete=false;
    sim.mStopped=sim.mOthersEjected;                                           // 0x87b664
    mCounts=frame.mUpdates.Counts();
    return frame;
}
} // namespace Moho
