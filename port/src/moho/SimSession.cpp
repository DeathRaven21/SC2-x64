#include "SimBoot.h"
#include "SimPrecision.h"
#include "LuaCallObserver.h"
#include "AiConstructionUtility.h"
#include "AiReconDB.h"
#include "AiMarker.h"
#include "AiSkirmishGlobalUtility.h"
#include "ArchiveFields.h"
#include "ArmyImpl.h"
#include "CAiBrain.h"
#include "CommandDB.h"
#include "CommandTaskActions.h"
#include "CommandTaskFactory.h"
#include "EffectManager.h"
#include "DecalBuffer.h"
#include "Entity.h"
#include "EntityDB.h"
#include "EntityRuntime.h"
#include "GameRulesImpl.h"
#include "HeightMap.h"
#include "LaunchInfo.h"
#include "LuaTable.h"
#include "LuaTransfer.h"
#include "NavigationManager.h"
#include "Prop.h"
#include "PropCreate.h"
#include "ResearchDB.h"
#include "ResearchQueue.h"
#include "ScrDiskWatcher.h"
#include "ScriptState.h"
#include "SessionAssets.h"
#include "SimArmyArchive.h"
#include "SimBeat.h"
#include "SimMapArchive.h"
#include "SimLog.h"
#include "SimOwnerArchive.h"
#include "PhysConstantsReflect.h"
#include "BuildOccupancy.h"
#include "SimChecksum.h"
#include "SimResources.h"
#include "SimSpawn.h"
#include "SimulationControl.h"
#include "SimulationMap.h"
#include <algorithm>
#include <limits>
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
void Invoke(lua_State* L,const char* name) {                                 // 0x880b80
    const int top=lua_gettop(L);
    lua_getglobal(L,name);
    // SetupSession, BeginSession and DestroySession each catch a script
    // exception and continue with their own next stage.
    LuaCallback(L,0,0,name);
    lua_settop(L,top);
}

std::vector<LuaObject> DecodeScenario(lua_State* L,const LaunchInfoNew& launch) {
    LuaObject scenario=LuaDecode(launch.mScenarioInfo,L);
    if (!LuaIsTable(scenario)) throw std::invalid_argument("ScenarioInfo must be a table");
    std::vector<LuaObject> teams;
    teams.reserve(launch.mTeamInfo.size());
    const int top=lua_gettop(L);
    try {
        scenario.Push();
        lua_newtable(L);
        for (auto& text:launch.mTeamInfo) {
            auto& team=teams.emplace_back(LuaDecode(text,L));
            if (!LuaIsTable(team)) throw std::invalid_argument("army setup must be a table");
            team.Push();
            lua_pushnumber(L,float(teams.size()));
            lua_setfield(L,-2,"ArmyIndex");
            lua_getfield(L,-1,"ArmyName");
            auto* name=lua_tostring(L,-1);
            if (!name) throw std::invalid_argument("army setup requires ArmyName");
            lua_pushvalue(L,-2);
            lua_setfield(L,-4,name);
            lua_pop(L,2);
        }
        lua_setfield(L,-2,"ArmySetup");
        lua_setglobal(L,"ScenarioInfo");
    } catch (...) {
        lua_settop(L,top);
        throw;
    }
    return teams;
}
} // namespace

// Owned maps hold mutable height samples. Read-only borrowed maps already
// carry the ranges of the source and cannot be modified by this simulation.
void STIMap::RefreshHeightRanges() const {
    constexpr int end=std::numeric_limits<int>::max();
    if (mOwned) mOwned->UpdateRanges({0,0,end,end});
}

class SimSession final : public SimBeatServices {
public:
    explicit SimSession(Sim& s) : sim(s) {}

    void BindRules(Sim& s) override { s.mRules->UpdateState(s.mLua); }
    void UpdatePaths(int) override {
        // SIM_Advance invokes the map's path service directly. The fallback
        // is reached only when a host omitted map initialization.
        throw std::logic_error("simulation has no path service");
    }
    void UpdateRecon(IAiReconDB& db,unsigned period) override {
        auto* recon=dynamic_cast<CAiReconDBImpl*>(&db);
        if (!recon) throw std::logic_error("simulation requires a ticking recon database");
        if (period) recon->Tick(period);
        else recon->RefreshIntel();
    }
    void AfterRecon() override { sim.mEffects->Update(); }
    void AfterEntities() override { sim.mEffects->Collect(); }
    void UpdateChecksum(Sim& s) override { SIM_UpdateChecksum(s); }

    Sim& sim;
    std::unique_ptr<IEffectManager> effects;
    CommandTaskFactory tasks;
    CommandTaskActions actions;
    bool running=false,restoring=false,armiesReady=false,decalsRead=false,effectsRead=false;
    enum class Utilities { Pending,FromMap,FromArchive };
    Utilities utilities=Utilities::Pending;
    std::unique_ptr<CDecalBuffer> decals;
    std::unique_ptr<CRandomStream> random;
    std::unique_ptr<AiMarkerUtility> graphs;
    std::shared_ptr<CSimResources> resources;
    std::unique_ptr<AiConstructionUtility> construction;
    std::unique_ptr<EntityDB> entities;
    std::unique_ptr<CCommandDB> commands;
    std::unique_ptr<CResearchCmdDB> research;
    std::unique_ptr<SimSpawnService> spawn;
    SessionAssets assets;
};

SimBoot::SimBoot()=default;

void SimBoot::Launch(LaunchInfoNew& launch,RRuleGameRulesImpl& rules,const SimInit& init,
                     const SimSessionOptions& options) {
    SimPrecision precision;
    InitializeMap(launch,rules,init);
    SetupSession(launch,options);
    // The game's lua_gc(L,10,0) first completes any partial collection
    // and runs two unlimited cycles. Stock 5.1 finishes any pending sweep
    // as part of fullgc. A second pass collects finalized userdata.
    lua_gc(mSim.mLua,LUA_GCCOLLECT,0);
    lua_gc(mSim.mLua,LUA_GCCOLLECT,0);
}

void SimBoot::SetupSession(const LaunchInfoNew& launch,const SimSessionOptions& host) {
    AllocateSession(launch,host,false);
}

void SimBoot::PrepareRestore(const LaunchInfoNew& launch,const SimSessionOptions& host) {
    if (mSkirmish || mSim.mSkirmish || !mArmies.empty() ||
        std::any_of(mSim.mArmies.begin(),mSim.mArmies.end(),[](auto* a) { return a!=nullptr; }))
        throw std::logic_error("simulation already has army owners");
    AllocateSession(launch,host,true);
    mSession->armiesReady=!launch.mArmies.empty();
    mArmies.reserve(launch.mArmies.size());
    mSim.mArmies.resize(launch.mArmies.size());
    for (auto*& army:mSim.mArmies)
        army=mArmies.emplace_back(std::make_unique<CArmyImpl>()).get();
}

void SimBoot::PrepareRestore(const LaunchInfoNew& launch,bool hasSkirmish,const SimSessionOptions& host) {
    PrepareRestore(launch,host);
    if (hasSkirmish) {
        mSkirmish=std::make_unique<AiSkirmishGlobalUtility>();
        mSim.mSkirmish=mSkirmish.get();
    }
    mSession->graphs=AiMarkerUtility::Load(mSim,mMapName.empty()?nullptr:mMapName.c_str(),mFiles);
    mSession->construction=std::make_unique<AiConstructionUtility>(mSim);
    mSim.mGraphs=mSession->graphs.get();
    mSim.mConstruction=mSession->construction.get();
    mSession->utilities=SimSession::Utilities::FromMap;
}

// The map supplies the occupancy object in place. The other service slots
// own allocations, including the shared resource collection. The initial
// empty services must be replaced in stream order as later fields can
// already refer back to them.
void SimBoot::ReadServices(gpg::ReadArchive& a) {
    auto& s=mSim;
    sim_archive::ReadOwned(a,s.mRandom,mSession->random);
    gpg::RRef owner{};
    ReadPhysConstants(a,s.mPhysConstants,&owner);
    archive_fields::Field(a,*const_cast<BuildOccupancy*>(s.mOccupancy));
    sim_archive::ReadResources(a,s.mResources,mSession->resources);
    SIM_Control(s).mFrameResources=mSession->resources;
    ReadArmies(a);
    sim_archive::ReadOwned(a,s.mCommandManager,mSession->commands);
    sim_archive::ReadOwned(a,s.mResearchCommands,mSession->research);
}

void SimBoot::ReadEntities(gpg::ReadArchive& a,int version) {
    // A version-one stream carries no AI owners. Keep any supplied by
    // the host, or accept the same empty set as three null pointers.
    if (version<2 && mSession->utilities==SimSession::Utilities::Pending)
        mSession->utilities=SimSession::Utilities::FromArchive;
    sim_archive::ReadOwned(a,mSim.mEntities,mSession->entities);
}

void SimBoot::ReadMapAreas(gpg::ReadArchive& a) {
    if (!mSession || !mSession->restoring || !mMap || mSim.mMap!=mMap.get())
        throw std::logic_error("restore requires an owned simulation map");
    Moho::ReadMapAreas(a,*mMap,SIM_Control(mSim));
}

void SimBoot::ReadArmies(gpg::ReadArchive& a) {
    if (!mSession || !mSession->restoring || mSession->armiesReady || !mArmies.empty())
        throw std::logic_error("restore requires an empty army list");
    ReadSimArmies(a,mSim,mArmies);
    mSession->armiesReady=true;
}

void WriteSimDecals(gpg::WriteArchive& a,Sim& sim) {                           // Sim +0x9ec
    gpg::RRef owner{};
    a.WritePointer(gpg::REF_MakeDynamic(SIM_Control(sim).decals),gpg::kTrackOwned,&owner);
}

void SimBoot::ReadDecals(gpg::ReadArchive& a) {
    if (!mSession || !mSession->restoring || mSession->decalsRead)
        throw std::logic_error("decal restoration requires a new session");
    auto& control=SIM_Control(mSim);
    if (!control.decals || mSession->decals.get()!=control.decals || !control.decals->mHandles.Empty())
        throw std::logic_error("restore requires an empty decal buffer");
    archive_fields::TransferOwned(a,mSession->decals);
    control.decals=mSession->decals.get();
    mSession->decalsRead=true;
}

void WriteSimEffects(gpg::WriteArchive& a,const Sim& sim) {                   // 0x88b9c5, Sim +0x8c8
    gpg::RRef owner{};
    a.WritePointer(gpg::REF_MakeDynamic(sim.mEffects),gpg::kTrackOwned,&owner);
}

void SimBoot::ReadEffects(gpg::ReadArchive& a) {                              // 0x88b3ba
    if (!mSession || !mSession->restoring || mSession->effectsRead ||
        !mSession->effects || mSession->effects.get()!=mSim.mEffects)
        throw std::logic_error("effect restoration requires a new session with an owned manager");
    auto& current=static_cast<CEffectManagerImpl&>(*mSession->effects);
    current.ForEachEffect([](auto&) { throw std::logic_error("restore requires an empty effect manager"); });
    std::unique_ptr<IEffectManager> loaded;
    archive_fields::TransferOwned(a,loaded);
    auto* manager=dynamic_cast<CEffectManagerImpl*>(loaded.get());
    if (!manager || &manager->GetSim()!=&mSim)
        throw std::logic_error("restored effect manager owner mismatch");
    mSession->effects=std::move(loaded);
    mSim.mEffects=mSession->effects.get();
    mSession->effectsRead=true;
}

// Sim version 2 added three owned pointers after the console flags. Each
// object points back to the preregistered simulation, even if no AI runs.
void WriteSimUtilities(gpg::WriteArchive& a,const Sim& sim) {                  // part of 0x88b650
    auto write=[&](auto* value) {
        gpg::RRef owner{};
        a.WritePointer(gpg::REF_MakeDynamic(value),gpg::kTrackOwned,&owner);
    };
    write(sim.mSkirmish);
    write(sim.mConstruction);
    write(sim.mGraphs);
}

void SimBoot::ReadUtilities(gpg::ReadArchive& a) {
    if (!mSession || !mSession->restoring || mSession->utilities!=SimSession::Utilities::Pending)
        throw std::logic_error("restore requires empty simulation utilities");
    archive_fields::TransferOwned(a,mSkirmish);
    archive_fields::TransferOwned(a,mSession->construction);
    archive_fields::TransferOwned(a,mSession->graphs);
    mSim.mSkirmish=mSkirmish.get();
    mSim.mConstruction=mSession->construction.get();
    mSim.mGraphs=mSession->graphs.get();
    mSession->utilities=SimSession::Utilities::FromArchive;
}

void SimBoot::FinishRestore() {
    if (!mSession || !mSession->restoring || mSession->running)
        throw std::logic_error("no simulation restore in progress");
    auto& s=mSim;
    if (!s.mEntities || !s.mCommandManager || !s.mResearchCommands ||
        s.mCommandManager->mSim!=&s || s.mResearchCommands->mSim!=&s ||
        mSession->utilities==SimSession::Utilities::Pending ||
        !mSession->armiesReady || mArmies.size()!=s.mArmies.size() || mSkirmish.get()!=s.mSkirmish ||
        mSession->graphs.get()!=s.mGraphs || mSession->construction.get()!=s.mConstruction ||
        (mSession->effectsRead && mSession->effects.get()!=s.mEffects) ||
        mSession->decals.get()!=SIM_Control(s).decals ||
        (mSession->decals && mSession->decals->mSim!=&s) ||
        (s.mGraphs && s.mGraphs->mSim!=&s) || (s.mConstruction && s.mConstruction->mSim!=&s) ||
        (mSkirmish && (mSkirmish->mSim!=&s || !s.mConstruction)))
        throw std::logic_error("restored simulation owner mismatch");
    for (size_t i=0;i<mArmies.size();++i) {
        auto& army=*mArmies[i];
        auto* brain=army.GetBrain();
        if (&army!=s.mArmies[i] || army.GetSim()!=&s || !brain || brain->mArmy!=&army || brain->mSim!=&s)
            throw std::logic_error("restored army owner mismatch");
    }
    for (auto& army:mArmies) army->GetBrain()->SetSkirmishOwner(mSkirmish);
    if (s.mMap) s.mMap->RefreshHeightRanges();
    if (mSkirmish && mSession->utilities==SimSession::Utilities::FromMap)
        s.mConstruction->Initialize();
    mSession->restoring=false;
    mSession->running=true;
}

void SimBoot::AllocateSession(const LaunchInfoNew& launch,const SimSessionOptions& host,bool restoring) {
    auto& s=mSim;
    if (mSession || s.mEntities || s.mSpawn || s.mCommandManager || s.mResearchCommands)
        throw std::logic_error("simulation session already initialized");
    if (!s.mMap || !s.mRules || !s.mLua)
        throw std::logic_error("initialize the simulation map before starting the session");
    if (!restoring && launch.mTeamInfo.size()!=launch.mArmies.size())
        throw std::invalid_argument("army launch and setup counts differ");
    mSession=std::make_unique<SimSession>(s);
    auto& owner=*mSession;
    owner.restoring=restoring;
    if (!s.mBeatServices) s.mBeatServices=&owner;
    if (!s.mCommandTasks) s.mCommandTasks=&owner.tasks;
    if (!s.mCommandActions) s.mCommandActions=&owner.actions;
    auto& control=SIM_Control(s);
    s.mConsole.mCheatsEnabled=launch.mUnknown88;
    s.mRequestSource=launch.mUnknown8c;
    control.rounds=launch.mUnknown90;
    s.mRequestTarget=launch.mUnknown94;
    control.betsEnabled=launch.mUnknown98;
    auto* L=s.mLua;
    if (!restoring) {
        auto watcher=host.watch ? std::make_unique<ScrDiskWatcherTask>(L,*host.watch)
                                : std::make_unique<ScrDiskWatcherTask>(L);
        s.mStage96C.NewThread(watcher.get(),true);
        watcher.release();
    }
    owner.decals=std::make_unique<CDecalBuffer>(s);
    control.decals=owner.decals.get();
    owner.random=std::make_unique<CRandomStream>(launch.mRandomSeed);
    s.mRandom=owner.random.get();
    s.mPhysConstants=std::make_unique<SPhysConstants>();

    Prop::RegisterReflection();
    auto teams=restoring ? std::vector<LuaObject>{}:DecodeScenario(L,launch);
    std::vector<SimInitialProp> mapProps;
    if (!restoring) {
        owner.graphs=AiMarkerUtility::Load(s,mMapName.empty()?nullptr:mMapName.c_str(),mFiles,
                                          !host.noProps && !host.props ? &mapProps : nullptr);
        s.mGraphs=owner.graphs.get();
        Invoke(L,"SetupSession");                                            // 0x8751ff
        s.mMap->RefreshHeightRanges();
    }
    owner.resources=std::make_shared<CSimResources>();
    s.mResources=owner.resources.get();
    control.mFrameResources=owner.resources;
    if (!restoring) {
        owner.construction=std::make_unique<AiConstructionUtility>(s);
        s.mConstruction=owner.construction.get();
    }

    owner.entities=std::make_unique<EntityDB>();
    s.mEntities=owner.entities.get();
    owner.commands=std::make_unique<CCommandDB>(&s);
    s.mCommandManager=owner.commands.get();
    owner.research=std::make_unique<CResearchCmdDB>(&s);
    s.mResearchCommands=owner.research.get();
    if (host.effects) s.mEffects=host.effects;
    else if (!s.mEffects) {
        owner.effects=std::make_unique<CEffectManagerImpl>(s);
        s.mEffects=owner.effects.get();
    }
    owner.spawn=std::make_unique<SimSpawnService>();
    s.mSpawn=owner.spawn.get();
    if (restoring) return;

    // SetupSession can replace the global and its Options table. The army
    // vector still points at the individual tables decoded before the call.
    auto options=LuaRawField(LuaRawField(LuaObject(L,LUA_GLOBALSINDEX),"ScenarioInfo"),"Options");
    CreateArmies(launch.mArmies,teams,options);
    owner.assets.Preload(s,host);
    if (!host.noProps) {
        const auto& initialProps=host.props ? *host.props:mapProps;
        for (auto& prop:initialProps) {
            if (host.createProp) host.createProp(s,prop);
            else CreateProp(s,prop.name.c_str(),prop.transform,prop.scale,prop.flag);
        }
    }
    Invoke(L,"BeginSession");                                                // 0x876b65
    InitializePrebuiltUnits(options);
    owner.running=true;
}

void SimBoot::DestroySession() {
    if (!mSession || !mSession->running) return;
    mSession->running=false;
    auto& s=mSim;
    Invoke(s.mLua,"DestroySession");                                          // 0x8780b1
    for (auto& entry:s.mEntities->Entries()) MarkDestroyed(*entry.second);
    while (!s.mDestroyed.empty()) {
        auto* entity=s.mDestroyed.front();
        s.mDestroyed.pop_front();
        if (s.mBeatServices) s.mBeatServices->DestroyEntity(*entity);
        else s.mSpawn->Retire(*entity);
    }
    for (auto* army:s.mArmies)
        if (army && army->mResearchQueue) army->mResearchQueue->Clear();
    if (mTerrain) {
        auto& nav=mTerrain->Navigation();
        nav.ClearAgents();
        nav.Paths().Clear();
    }
    s.mBeatComplete=true;
}

SimBoot::~SimBoot() {
    DestroySession();
    if (mScript || mSession) {
        mSim.mStage96C.DestroyThreads();
        mSim.mStage958.DestroyThreads();
        mSim.mTaskStage.DestroyThreads();
        mSim.mStage994.DestroyThreads();
    }
    // Sim exposes borrowed views. Only invalidate the view belonging to
    // this owner and clear it before the owned object's destructor runs.
    auto release=[](auto& view,auto& owner) {
        if (view==owner.get()) view=nullptr;
        owner.reset();
    };
    if (mSession) {
        // Remove partial spawns and deferred spatial entries while the map
        // and the entity ID pools are still available.
        // No further beat runs after DestroySession. Apply the same set
        // cleanup as EntityDB::Update before the first deferred destructor.
        // A cargo unit can precede its carrier in the retirement queue.
        if (auto& db=mSession->entities; db && !db->mDeferred.empty())
            db->ReleaseDeferred();
        release(mSim.mSpawn,mSession->spawn);
    }
    mTerrain.reset();
    if (mSession) {
        release(mSim.mCommandManager,mSession->commands);
        release(mSim.mResearchCommands,mSession->research);
    }
    ClearArmies();
    if (mSession) {
        release(mSim.mEntities,mSession->entities);
        release(mSim.mRandom,mSession->random);
        release(mSim.mConstruction,mSession->construction);
        release(mSim.mGraphs,mSession->graphs);
    }
    ClearSkirmish();
    mSim.mConsole.mValues.clear();
    if (mSession) {
        release(mSim.mEffects,mSession->effects);
        if (mSim.mControl && mSim.mControl->decals==mSession->decals.get())
            mSim.mControl->decals=nullptr;
        mSession->decals.reset();
        if (mSim.mBeatServices==mSession.get()) mSim.mBeatServices=nullptr;
        if (mSim.mCommandTasks==&mSession->tasks) mSim.mCommandTasks=nullptr;
        if (mSim.mCommandActions==&mSession->actions) mSim.mCommandActions=nullptr;
    }
    SIM_CloseLog(mSim);
    if (mAttached) mSim.mRules->DetachState(mScript->Get());
    if (mSession) {
        if (mSim.mControl && mSim.mControl->mFrameResources.lock()==mSession->resources)
            mSim.mControl->mFrameResources.reset();
        release(mSim.mResources,mSession->resources);
    }
}
} // namespace Moho
