#pragma once
#include "../src/moho/StockGameData.h"
#include "stock_world_input.h"
#include "../src/moho/LocalSaveSlots.h"
#include "../src/moho/SessionLaunch.h"
#include "../src/moho/SimArchive.h"
#include "../src/moho/SavedGameLaunch.h"
#include "../src/moho/GameSessionManager.h"
#include "../src/moho/SavedGameSimulation.h"
#include "../src/moho/SavedGameWriter.h"
#include "../src/moho/ResearchQueue.h"
#include "../src/moho/ResearchPanel.h"
#include <filesystem>
#include <functional>
#include <string>
#include <utility>

#ifndef _WINDOWS_
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace stocksave {
using namespace Moho;
using stockskirmish::Require;
namespace fs=std::filesystem;
class Session;
using Observer=std::function<void(Sim&,freshproduction::LocalClient&,Session&)>;

namespace detail {
// SavedGameWriter normally replaces its destination. Give it an exclusive
// staging directory and publish with a no-replacement move so another file
// created between the initial check and callback remains untouched.
class NewFile {
    fs::path slot,work,file;
public:
    explicit NewFile(const std::string& path) : slot(path),work(path+".writing"),file(work/"game.sav") {
        Require(ValidSaveSlot(path),"invalid local save name");
        Require(!fs::exists(fs::symlink_status(slot)),"save already exists");
        Require(fs::create_directory(work),"save staging directory exists");
    }
    ~NewFile() {
        std::error_code ec;
        fs::remove(file,ec);
        fs::remove(work,ec);
    }
    NewFile(const NewFile&)=delete;
    NewFile& operator=(const NewFile&)=delete;
    std::string Temporary() const { return file.string(); }
    void Publish() {
        Require(IsSavedGame(Temporary()),"saved file was not finalized");
        Require(::MoveFileW(file.c_str(),slot.c_str())!=0,"cannot publish saved game");
    }
};

inline void Register() {
    SIM_RegisterArchive();
    SESSION_RegisterSavedGame();
    gpg::SER_RunHelpers();
}
inline SavedGameLaunch ReadSlot(const std::string& path,lua_State* user,bool skirmish=false) {
    const bool preview=ValidSaveSlot(path);
    auto expected=skirmish?LocalSaveSlots::Kind::Skirmish:LocalSaveSlots::Kind::Campaign;
    Require((preview || LocalSaveSlots::Inspect(path)==expected) &&
            fs::is_regular_file(fs::symlink_status(path)),
            "missing local save");
    Register();
    SavedGameReader reader(path);
    Require(reader.Open(),"saved game header");
    auto saved=PrepareSavedGameLaunch(reader,user);
    Require(saved.mInfo && saved.mInfo->mOriginal && saved.Session() && saved.mClients,
            "missing saved launch");
    return saved;
}
inline std::string Field(const LuaObject& table,const char* field) {
    auto* L=table.State();
    Require(L && table.Push() && lua_istable(L,-1),"missing saved settings");
    lua_getfield(L,-1,field);
    std::string text=lua_isstring(L,-1)?lua_tostring(L,-1):"";
    lua_pop(L,2);
    return text;
}

inline std::string ScriptOperation(const LuaObject& scenario) {
    if (Field(scenario,"type")!="campaign") return {};
    auto id=Field(scenario,"name");
    Require(id.size()>7 && id.size()<=64 && id.compare(0,7,"SC2_CA_")==0 &&
            id.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")==std::string::npos &&
            Field(scenario,"map")=="/maps/"+id+"/"+id+".scmap","invalid local campaign scenario");
    return id;
}
} // namespace detail

// Check the same header, session and client records used on launch before
// closing either file menu. Decoding scenario mods sets __active_mods,
// so use a private Lua state while the old match is still running.
inline std::unique_ptr<SavedGameLaunch> ReadSkirmish(const std::string& path) {
    try {
        ScriptState scratch;
        auto saved=detail::ReadSlot(path,scratch.Get(),true);
        auto scenario=LuaDecode(saved.mInfo->mScenarioInfo,scratch.Get());
        auto map=detail::Field(scenario,"map");
        if (detail::Field(scenario,"type")=="campaign" || !STIMap::HasTerrain(map.c_str())) return {};
        return std::make_unique<SavedGameLaunch>(std::move(saved));
    } catch (const std::exception&) {
        return {};
    }
}

// One backend per match. It holds only launch metadata after boot. The
// simulation, client, view and Lua objects remain owned by the caller.
class Session {
    std::shared_ptr<LaunchInfoNew> original;
    std::shared_ptr<SSessionSaveData> data;
    SavedGameManager manager;
    std::shared_ptr<GameSessionManager> skirmish;
    std::string scenario,name="Skirmish",error;
    // SinglePlayerLaunch.lua can start an operation without creating
    // a campaign manager. Its scenario still needs the campaign services.
    std::string scriptOperation;
    bool applied=false;
    static bool IsMission(const SavedGameManager& game) {
        return game.mPresent && game.mGame.mUnknownDD && game.mGame.mUnknown84=="Campaign";
    }
    friend int Run(bool,Observer,const char*,const char*,CD3DDeviceResources*,
                   const char*,const stockskirmish::Match*,
                   const std::function<void(LaunchInfoNew&)>&,SessionLaunch*,const stockskirmish::Loading&,
                   std::unique_ptr<SavedGameLaunch>);

    void Capture(LaunchInfoNew& launch) {
        detail::Register();
        original=launch.Restart();
        // Restart normally chooses a new seed. A save preserves this match.
        original->mRandomSeed=launch.mRandomSeed;
        scenario=launch.mScenarioInfo;
    }

    // Read the archive preamble once. Its original launch selects the
    // catalog before the simulation deserializes blueprint references.
    std::string Prepare(const std::string& path,SavedGameLaunch& launch) {
        ScriptState user;
        if (!launch.mInfo) launch=detail::ReadSlot(path,user.Get());
        auto& info=*launch.mInfo;
        data=launch.Session();
        if (launch.mManager) {
            manager=*launch.mManager;
            // SavedGameSession::Read uses the base manager factory. Earlier
            // local saves could have a v2 archive without an actual roster.
            if (manager.mPresent && !manager.mGame.mUnknownDD && !manager.mGame.mPlayers.empty())
                skirmish=GameSessionManager::Create(manager.mGame,manager.mIndex);
        }
        original=info.mOriginal;
        scenario=info.mScenarioInfo;
        name=launch.mName;
        Require(original && data && launch.mClients,"missing saved launch");
        const auto savedScenario=LuaDecode(scenario,user.Get());
        const auto map=detail::Field(savedScenario,"map");
        Require(!map.empty(),"missing saved map");
        if (IsMission(manager)) {
            const auto& id=manager.mGame.mUnknown48;
            Require(id.size()>7 && id.compare(0,7,"SC2_CA_")==0 &&
                    id.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")==std::string::npos &&
                    map=="/maps/"+id+"/"+id+".scmap","campaign manager and map disagree");
            name=id;
        } else if (!manager.mPresent && (name.compare(0,7,"SC2_CA_")==0 ||
                    detail::Field(savedScenario,"type")=="campaign")) {
            scriptOperation=detail::ScriptOperation(savedScenario);
            // Earlier previews stored the operation ID instead of the map.
            Require(!scriptOperation.empty() && (scriptOperation==name || map==name),
                    "saved operation and map disagree");
            name=scriptOperation;
        }
        return map;
    }

    int Load(SavedGameLaunch& launch,const std::string& map,RRuleGameRulesImpl& rules,CDiskWatchHost& watch,
             const Observer& observe,const stockskirmish::Loading& loading) {
        if (loading.mountMission) loading.mountMission();
        auto& info=*launch.mInfo;
        loading.Run("Preload Terrain",[&](CBackgroundTaskControl*) {
            info.mMap=STIMap::LoadTerrain(map.c_str());
        });
        Require(bool(info.mMap),"cannot open saved map");
        info.mUnknown6c=original->mUnknown6c;
        SimInit init;
        init.groups=loading.groups;
        init.mapName=map.c_str();
        SimSessionOptions options;
        options.watch=&watch;
        SimBoot boot;
        LaunchSavedGame(boot,info,rules,init,options);
        info.mArchive.reset();
        auto& sim=boot.State();
        {
            freshproduction::LocalClient client(sim,std::move(launch.mClients));
            client.launch=&info;
            observe(sim,client,*this);
            client.onFrame={};
        }
        boot.DestroySession();
        return 0;
    }

    void Write(const std::string& path,stockworld::Session& view) {
        auto& sim=view.sim;
        Require(original && !sim.mStopped && !sim.mOthersEjected && sim.mTick==view.receiver.tick,
                "save requires an active published frame");
        detail::NewFile target(path);
        ScriptState user;
        std::vector<std::string> armies;
        for (auto& team:original->mTeamInfo)
            armies.push_back(detail::Field(LuaDecode(team,user.Get()),"PlayerName"));
        Require(armies.size()==sim.mArmies.size(),"saved army settings");
        auto savedScenario=LuaDecode(scenario,user.Get());
        // The retail world loader opens mSessionName as the terrain path.
        // Use the same terrain field for both session types. The preamble
        // keeps the menu caption (operation ID for local campaign saves).
        const auto sessionName=detail::Field(savedScenario,"map");
        Require(!sessionName.empty(),"missing map in save header");
        auto header=CaptureGameHeader(sessionName,int(sim.mFocusArmy),armies,savedScenario,original);
        auto groups=std::make_shared<SSessionSaveData>();
        groups->mVersion2=true;
        for (auto& [id,record]:view.receiver.Entries()) {
            auto* unit=dynamic_cast<UserUnit*>(record.object.get());
            if (!unit || unit->mDead) continue;
            for (const auto& key:unit->mSelectionSets) groups->mSelectionSets.emplace(id,key);
        }
        bool done=false;
        SavedGameWriter request(target.Temporary(),name,{},[&](const SimSaveResult& r) {
            if (!r.success) throw std::runtime_error(r.error);
            done=true;
        });
        Require(request.Begin(std::move(header)),"save header");
        request.WriteSession(groups,skirmish?skirmish->ForSave():manager);
        SimSaveDriver driver(view.driver,sim);
        driver.Request(request);
        // IsOpEnded may short-circuit the simulation record even when the
        // driver reports success. Only publish after its final archive reset.
        const unsigned before=request.Writer().mResets;
        driver.Poll(true,{});
        const bool wroteSim=request.Writer().mResets!=before;
        driver.Poll(false,{});
        Require(wroteSim,"the operation has ended");
        Require(done,"missing save completion");
        target.Publish();
    }

public:
    // A PC campaign filename identifies its menu only. Decode the launch
    // and verify its operation before leaving the current title or battle.
    static std::unique_ptr<SavedGameLaunch> ReadCampaign(const std::string& file) {
        try {
            Session check;
            auto saved=std::make_unique<SavedGameLaunch>();
            auto map=check.Prepare(file,*saved);
            if (check.Campaign() && STIMap::HasTerrain(map.c_str())) return saved;
        } catch (const std::exception&) {}
        return {};
    }
    bool Loaded() const { return bool(data); }
    bool ScriptCampaign() const { return !scriptOperation.empty(); }
    bool Campaign() const { return ScriptCampaign() || IsMission(manager); }
    const std::string& Operation() const {
        return ScriptCampaign()?scriptOperation:manager.mGame.mUnknown48;
    }
    const SavedGameManager& Manager() const { return manager; }
    const std::shared_ptr<GameSessionManager>& SkirmishManager() const { return skirmish; }
    const LaunchInfoNew& Original() const {
        Require(bool(original),"missing original match");
        return *original;
    }
    bool Save(const char* path,stockworld::Session& view) {
        error.clear();
        try {
            Write(path?path:"",view);
            return true;
        } catch (const std::exception& e) {
            error=e.what();
            return false;
        }
    }
    const std::string& LastError() const { return error; }

    // Call after the first full frame and the script bindings for its units.
    void Restore(stockworld::Session& view) {
        if (!Loaded() || applied) return;
        auto& sim=view.sim;
        auto& player=view.receiver.Player();
        Require(view.receiver.tick==sim.mTick && player.armies.size()==sim.mArmies.size(),
                "load requires a published frame");
        // CommandDBArchive assigns existing orders to source 0x80 on load.
        // The local source starts allocating fresh predictions at zero.
        for (unsigned i=0;i<player.armies.size();++i) {
            auto& source=*sim.mArmies[i];
            auto& shown=*player.armies[i];
            // A normal first frame carries research names and flags only.
            // The simulation increments the level on start and clears bit
            // zero on completion. An in-progress level is already paid.
            for (auto& [id,tech]:source.mResearch) if (auto* state=shown.FindResearch(id)) {
                state->count=tech.mLevel;
                state->completed=tech.mLevel-(tech.mLevel && (tech.mFlags&1));
                state->flags=tech.mFlags;
            }
            std::vector<ResearchCmdId> ids;
            std::unique_ptr<ResearchPanel> panel;
            if (source.mResearchQueue) for (auto& link:source.mResearchQueue->Commands()) {
                auto* command=link.Get();
                if (!command) continue;
                ids.push_back(command->Id());
                if (i!=unsigned(view.orders.view.army)) continue;
                const auto& order=command->mConstant;
                auto* state=shown.FindResearch(order.mWord4);
                if (!state || order.mWord8!=state->count) continue;
                // A purchase waiting behind the current task has not been
                // charged yet. Restore its reservation once, in queue order.
                if (!panel) {
                    panel=std::make_unique<ResearchPanel>(view.L,view.orders);
                    panel->Load();
                }
                const auto cost=unsigned(panel->Cost(order.mWord4));
                state->flags|=8;
                ++state->count;
                state->costs.resize(state->count);
                state->costs.back()=cost;
                shown.mResearchSpent+=cost;
            }
            shown.mResearchQueue.Apply(player.research,ids);
        }
        if (!data->mSelectionSets.empty()) {
            auto sets=std::make_shared<SavedSelectionSets>(data->mSelectionSets);
            RestoreSelectionSets(view.orders,sets);
        }
        applied=true;
    }
};

inline int Run(bool ai,Observer observe,const char* gameData,const char* shaders,
               CD3DDeviceResources* devices,const char* loadFile=nullptr,
               const stockskirmish::Match* choice=nullptr,
               const std::function<void(LaunchInfoNew&)>& recorded={},SessionLaunch* pending=nullptr,
               const stockskirmish::Loading& loading={},std::unique_ptr<SavedGameLaunch> prepared={}) {
    Session session;
    auto play=[&](Sim& sim,freshproduction::LocalClient& client) { observe(sim,client,session); };
    auto capture=[&](LaunchInfoNew& launch) {
        session.Capture(launch);
        if (recorded) recorded(launch);
    };
    std::function<int(RRuleGameRulesImpl&,CDiskWatchHost&)> resume;
    SavedGameLaunch saved;
    if (prepared) {
        Require(loadFile && prepared->mInfo,"startup save request");
        saved=std::move(*prepared);
    }
    std::string map;
    auto selectMods=[&]() -> std::string {
        // WldSession passes the launch's encoded selection to the rules
        // loader for every session, including managed skirmishes and saves.
        if (loadFile) {
            map=session.Prepare(loadFile,saved);
            return saved.mInfo->mScenarioMods;
        }
        if (!pending || !pending->mInfo) return {};
        if (!pending->mManager) {
            ScriptState user;
            session.scriptOperation=detail::ScriptOperation(LuaDecode(pending->mInfo->mScenarioInfo,user.Get()));
            if (session.ScriptCampaign()) session.name=session.scriptOperation;
        }
        return pending->mInfo->mScenarioMods;
    };
    if (loadFile) resume=[&](RRuleGameRulesImpl& rules,CDiskWatchHost& watch) {
        return session.Load(saved,map,rules,watch,observe,loading);
    };
    // The frontend built the team tables, command sources and client
    // manager together. Keep those exact objects for the first local beat.
    if (pending) {
        Require(!loadFile && pending->mLocalIndex==0 && pending->mInfo &&
                pending->mInfo->AsNew() && pending->mClients,"invalid frontend launch");
        resume=[&](RRuleGameRulesImpl& rules,CDiskWatchHost& watch) {
            auto& info=*pending->mInfo->AsNew();
            if (loading.mountMission) loading.mountMission();
            loading.Run("Preload Terrain",[&](CBackgroundTaskControl*) {
                info.mMap=STIMap::LoadTerrain(pending->mName.c_str());
            });
            Require(info.mMap && info.mUnknown68==0,"frontend terrain or local player");
            info.mUnknown6c=Moho::StockGameData::Language();
            SimBoot boot;
            SimInit init;
            init.groups=loading.groups;
            init.mapName=pending->mName.c_str();
            SimSessionOptions options;
            options.watch=&watch;
            boot.Launch(info,rules,init,options);
            auto& sim=boot.State();
            Require(sim.mTick==0 && sim.mArmies.size()==info.mTeamInfo.size(),"frontend armies");
            capture(info);
            // Keep the actual skirmish manager and its local player index,
            // as SavedGameRequests does when writing the session preamble.
            if (pending->mManager && !pending->mManager->IsCampaign()) {
                session.skirmish=pending->mManager;
                session.manager=session.skirmish->ForSave();
            } else if (pending->mManager) {
                auto game=pending->mManager->ForSave();
                if (Session::IsMission(game)) {
                    session.name=game.mGame.mUnknown48;
                    session.manager=std::move(game);
                }
            }
            {
                freshproduction::LocalClient client(sim,std::move(pending->mClients));
                client.launch=&info;
                client.initialFrame=false;
                play(sim,client);
            }
            boot.DestroySession();
            return 0;
        };
    }
    return stockskirmish::Run(ai,play,gameData,shaders,devices,false,choice,capture,resume,{},loading,selectMods);
}
} // namespace stocksave
