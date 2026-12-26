#pragma once
#include "../src/moho/StockGameData.h"
#include "localclient_native.h"
#include "stock_power.h"
#include "stock_frame_native.h"
#include "../src/moho/CameraImpl.h"
#include "../src/moho/SharedRandom.h"
#include "../src/moho/ScmFactory.h"
#include "../src/moho/ScaResource.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/DecalBuffer.h"
#include "../src/moho/D3DDeviceResources.h"
#include "../src/moho/D3DTextureResource.h"
#include "../src/moho/PrefetchSet.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/LuaCallObserver.h"
#include "../src/moho/LuaTransfer.h"
#include "../src/moho/PropCreate.h"
#include "../src/moho/SimBeat.h"
#include "../src/moho/SimResources.h"
#include "../src/moho/VirtualFileSystem.h"
#include "../src/moho/StockGameData.h"
#include "../src/moho/WldLoadTask.h"
#include <cmath>
#include <cstring>
#include <functional>
#include <map>
#include <vector>

namespace stockskirmish {
using namespace Moho;

inline void Require(bool ok,const char* why) {
    if (!ok) throw std::runtime_error(why);
}

struct Errors final : LuaCallObserver {
    unsigned count=0,fatal=0;
    void OnError(const char* method,const char* text) noexcept override {
        ++count;
        for (auto name:{"SetupSession","BeginSession","OnCreateArmyBrain","DestroySession","lua_resume"})
            if (!std::strcmp(method,name)) ++fatal;
        std::fprintf(stderr,"callback %s %s\n",method,text);
    }
};

inline void Script(lua_State* L,const char* code) {
    if (gpg::LoadLuaChunk(L,code,"@skirmish") || lua_pcall(L,0,0,0))
        throw std::runtime_error(lua_tostring(L,-1) ? lua_tostring(L,-1) : "script failed");
    Require(!lua_gettop(L),"unbalanced simulation script stack");
}

// The first reflected type installed on a fresh Lua state leaves one
// nil at 0x509164. A player object can install the shared GC callback
// before categories are bound. That path has no first-use result.
template<class Install> void BindReflected(lua_State* L,Install install) {
    Require(!lua_gettop(L),"stack before reflected type initialization");
    lua_getfield(L,LUA_REGISTRYINDEX,"__reftype_gc");
    bool first=lua_isnil(L,-1);
    lua_pop(L,1);
    install();
    if (first) {
        Require(lua_gettop(L)==1 && lua_isnil(L,-1),"first reflected type registration");
        lua_pop(L,1);
    }
    Require(!lua_gettop(L),"reflected type binding stack balance");
}

template<class Install> void BindCategories(lua_State* L,Install install) {
    BindReflected(L,install);
    Script(L,"assert(type(moho.EntityCategory.__add)=='function' and "
             "type(EntityCategoryEmpty)=='function' and type(EntityCategoryGetUnitList)=='function')");
}

// Sync is replaced after every publication. Read the last score pair sent
// to the player, including when several non-scoring frames follow it.
struct PublishedScores {
    bool published=false,both=false;
    double values[2]{};
    std::unique_ptr<ScriptState> receiver;
    void Observe(const SimFrame& frame) {
        published=true;
        if (!frame.mArmyStatsSyncRequested || frame.mSync.empty()) return;
        if (!receiver) receiver=std::make_unique<ScriptState>();
        auto* L=receiver->Get();
        struct Restore {
            lua_State* L;
            int top;
            ~Restore() { lua_settop(L,top); }
        } restore{L,lua_gettop(L)};
        auto sync=LuaDecode(frame.mSync,L);
        Require(sync.Push() && lua_istable(L,-1),"decoding player score frame");
        lua_getfield(L,-1,"Score");
        if (!lua_istable(L,-1)) return;
        double pair[2]{};
        for (int i=0;i<2;++i) {
            lua_rawgeti(L,-1,i+1);
            if (!lua_istable(L,-1)) return;
            lua_getfield(L,-1,"score");
            if (lua_type(L,-1)!=LUA_TNUMBER) return;
            pair[i]=lua_tonumber(L,-1);
            lua_pop(L,2);
        }
        values[0]=pair[0];
        values[1]=pair[1];
        both=true;
    }
    void Verify(lua_State* simulation) const {
        if (published) Require(both,"missing published scores for both armies");
        else Script(simulation,"assert(Sync.Score[1].score and Sync.Score[2].score)");
    }
};

// The omitted choice keeps the original regression fixture and its exact
// asset counts. A configured player session gets its ID and army slots
// from the mounted skirmish catalog before booting a new simulation.
struct Match {
    struct Side {
        std::string army;
        int faction,team;          // Positive team, 0 for FFA, -1 for an unassigned lobby slot.
        unsigned color;            // Zero-based index into the game's palette.
        std::string personality;   // Empty for a local/idle human.
    };
    std::string id="SC2_MP_001";
    std::vector<Side> sides={{"ARMY_1",1,1,0,{}},{"ARMY_2",2,2,1,"Normal"}};
    std::map<std::string,std::string> settings;
    unsigned seed=73531;
    std::string Base() const { return "/maps/"+id+"/"+id; }
    std::string Option(const char* key) const {
        auto found=settings.find(key);
        return found==settings.end()?std::string{}:found->second;
    }
    bool TwoHumans() const {
        return sides.size()==2 && sides[0].personality.empty() && sides[1].personality.empty();
    }
    // lobbyOptions.lua lists None, Three (default) and Infinite. This
    // multiplayer-only key has no index on the skirmish options screen.
    int Timeouts() const {
        const auto it=settings.find("Timeouts");
        if (it==settings.end() || it->second=="3") return 3;
        if (it->second=="0") return 0;
        if (it->second=="-1") return -1;
        throw std::runtime_error("invalid multiplayer timeout allowance");
    }
    // SinglePlayerLaunch.lua leaves FFA at Team=1. The lobby can also
    // send Team=0. Only values above 1 form teams in simInit.lua.
    void ValidateSeats(bool serialized=false) const {
        Require(!sides.empty() && sides.size()<=8,"invalid army count");
        for (unsigned i=0;i<sides.size();++i) {
            const auto& side=sides[i];
            Require(side.faction>=1 && side.faction<=3,"invalid player faction");
            Require(side.team>=(serialized?-1:1) && side.team<=8 && side.color<10,
                    "invalid team or color");
            Require(!side.army.empty(),"missing army start");
            for (unsigned j=0;j<i;++j) {
                Require(sides[j].army!=side.army,"duplicate starting position");
                Require(sides[j].color!=side.color,"duplicate army color");
            }
        }
    }
    void Validate(bool ai) const {
        ValidateSeats();
        for (unsigned i=ai?1:2;i<sides.size();++i)
            Require(!sides[i].personality.empty(),"missing AI personality");
    }
};

inline void Players(LaunchInfoNew& launch,lua_State* L,bool ai,const Match* choice=nullptr) {
    const Match defaults;
    const auto& match=choice?*choice:defaults;
    auto scenario=match.Base()+"_scenario.lua";
    Script(L,"doscript('/lua/dataInit.lua')");
    lua_getglobal(L,"doscript");
    lua_pushstring(L,scenario.c_str());
    if (lua_pcall(L,1,0,0)) {
        auto* reason=lua_tostring(L,-1);
        throw std::runtime_error(reason?reason:"scenario load failed");
    }
    Script(L,R"lua(
        ScenarioInfo.Options={TeamLock='locked',Victory='demoralization',PrebuiltUnits='Off',
            NoRushOption='Off',FogOfWar='explored',UnitCap=500,CivilianAlliance='neutral'}
    )lua");
    lua_getglobal(L,"ScenarioInfo");
    lua_getfield(L,-1,"Options");
    if (!ai && choice && match.TwoHumans()) {
        lua_pushnumber(L,match.Timeouts());
        lua_setfield(L,-2,"Timeouts");
    }
    // These are keys from the PC lobby. Preserve the numeric unit cap and
    // other launch defaults whose Lua types differ from the menu labels.
    for (auto* key:{"Victory","TeamSpawn","NoRushOption","FogOfWar","GameSpeed"}) {
        auto value=match.Option(key);
        if (!value.empty()) {
            lua_pushstring(L,value.c_str());
            lua_setfield(L,-2,key);
        }
    }
    lua_pop(L,1);
    launch.mScenarioInfo=LuaEncode(LuaObject(L,-1));
    lua_pop(L,1);
    for (unsigned index=0;index<match.sides.size();++index) {
        const auto& seat=match.sides[index];
        const bool human=index==0 || (index==1 && !ai);
        auto number=std::to_string(index+1);
        auto name=std::string(human?"Player ":"AI ")+number;
        lua_newtable(L);
        lua_pushstring(L,seat.army.c_str());
        lua_setfield(L,-2,"ArmyName");
        lua_pushstring(L,name.c_str());
        lua_setfield(L,-2,"PlayerName");
        lua_pushinteger(L,seat.faction);
        lua_setfield(L,-2,"Faction");
        lua_pushinteger(L,seat.team+1);
        lua_setfield(L,-2,"Team");
        for (auto* field:{"ArmyColor","PlayerColor"}) {
            lua_pushinteger(L,seat.color);
            lua_setfield(L,-2,field);
        }
        lua_pushboolean(L,human);
        lua_setfield(L,-2,"Human");
        if (!human) {
            lua_pushstring(L,seat.personality.c_str());
            lua_setfield(L,-2,"AIPersonality");
        }
        launch.mTeamInfo.push_back(LuaEncode(LuaObject(L,-1)));
        lua_setglobal(L,("player"+number).c_str());
        auto& army=launch.mArmies.emplace_back();
        if (human) army.mCommandSources.Add(index);
    }
}

inline Unit& Actor(Sim& sim,unsigned id) {
    auto* e=sim.mEntities->Find(EntId{id});
    auto* unit=e ? e->AsUnit():nullptr;
    Require(unit && unit->GetUnitBlueprint(),"missing starting unit");
    return *unit;
}

inline void CheckStart(Sim& sim) {
    Require(sim.mTick==0 && sim.mArmies.size()==2,"invalid army setup");
    Require(sim.mResources && sim.mResources->Deposits().size()==72,"deposit count");
    Require(ActivePropInstances()==2207 && CDecalHandle::InstanceCount()==72,"missing trees or decals");
    Script(sim.mLua,R"lua(
        assert(Scenario and Scenario.Armies and Scenario.MasterChain._MASTERCHAIN_.Markers)
        assert(ArmyBrains[1]:GetFactionIndex()==1 and ArmyBrains[2]:GetFactionIndex()==2)
        assert(ArmyBrains[1]:GetCurrentUnits(categories.COMMAND)==1)
        assert(ArmyBrains[2]:GetCurrentUnits(categories.COMMAND)==1)
    )lua");
    const char* ids[][3]={{"uul0001","uul0002","uul0002"},{"ucl0001","ucl0002","ucl0002"}};
    for (unsigned side=0;side<2;++side) for (unsigned slot=0;slot<3;++slot) {
        auto& unit=Actor(sim,(side<<20)+slot);
        constexpr int bones[][3]={{55,15,15},{39,33,33}};
        Require(unit.mVariable.mScmResource && unit.BoneCount()==bones[side][slot],"missing unit skeleton");
        Require(unit.GetUnitBlueprint()->mBlueprintId==ids[side][slot],"wrong starting army");
    }
    std::printf("launch %d props %d decals %zu deposits\n",
        ActivePropInstances(),CDecalHandle::InstanceCount(),sim.mResources->Deposits().size());
}

inline void CheckMatch(Sim& sim,const Match& match) {
    Require(sim.mTick==0 && sim.mArmies.size()==match.sides.size(),"invalid skirmish armies");
    Require(sim.mResources && !sim.mResources->Deposits().empty(),"missing map resources");
    Script(sim.mLua,R"lua(
        assert(Scenario and Scenario.Armies and Scenario.MasterChain._MASTERCHAIN_.Markers)
        for i,brain in ipairs(ArmyBrains) do
            assert(brain:GetCurrentUnits(categories.COMMAND)==1)
        end
    )lua");
    const char* ids[][2]={{"uul0001","uul0002"},{"ucl0001","ucl0002"},{"uil0001","uil0002"}};
    for (unsigned side=0;side<match.sides.size();++side) {
        auto& seat=match.sides[side];
        auto faction=seat.faction;
        Require(sim.mArmies[side]->mConstant.mArmyName==seat.army,"wrong starting marker");
        Require(sim.mArmies[side]->mVariable.mFaction+1==faction,"wrong starting faction index");
        for (unsigned slot=0;slot<3;++slot) {
            auto& unit=Actor(sim,(side<<20)+slot);
            Require(unit.mVariable.mScmResource && unit.BoneCount()>0,"missing starting skeleton");
            Require(unit.GetUnitBlueprint()->mBlueprintId==ids[faction-1][slot!=0],"wrong starting faction");
        }
        auto& commander=Actor(sim,side<<20);
        auto p=commander.GetPosition();
        std::printf("Start %u %s faction %d %s at %.1f %.1f\n",side+1,
                    seat.army.c_str(),faction,ids[faction-1][0],p.x,p.z);
    }
    std::printf("launch %d props %d decals %zu deposits\n",
        ActivePropInstances(),CDecalHandle::InstanceCount(),sim.mResources->Deposits().size());
}

// A local client without a frame consumer advances the simulation but
// leaves the frame publisher idle. Live game tests need that publication
// every beat, including deferred entity destruction and command cleanup.
inline void PublishFrames(Sim& sim,freshproduction::LocalClient& client) {
    Require(!client.onFrame,"frame receiver already bound");
    client.onFrame=[&sim](const SimFrame& frame) {
        Require(frame.mTick==sim.mTick,"published skirmish tick");
    };
}

inline void Move(Sim& sim,freshproduction::LocalClient& client) {
    auto& actor=Actor(sim,0);
    auto goal=actor.GetPosition();
    goal.x+=8;
    BVIntSet selected;
    selected.Add(actor.GetId().value);
    SUnitCommand order(UNITCOMMAND_Move);
    order.mId=119;
    order.mTarget={STITARGET_Position,{0xf0000000u},goal};
    client.send.IssueCommand(selected,order,true,false);
    bool queued=false;
    for (int i=0;i<180;++i) {
        client.Advance();
        queued|=actor.mCommandQueue && actor.mCommandQueue->Front();
    }
    auto p=actor.GetPosition();
    Require(queued && actor.mCommandQueue && !actor.mCommandQueue->Front(),"commander move queue");
    Require(std::hypot(goal.x-p.x,goal.z-p.z)<.5f,"commander move target");
    std::printf("moved %.9g %.9g tick %d\n",p.x,p.z,sim.mTick);
}

inline void Skirmish(Sim& sim,freshproduction::LocalClient& client) {
    bool partial=false;
    for (int tick=1;tick<=6000;++tick) {
        client.Advance();
        Require(!lua_gettop(sim.mLua),"AI beat left values on the main Lua stack");
        Require(sim.mTick==tick,"AI simulation failed to advance");
        if (sim.mOthersEjected) {
            Require(sim.mStopped && tick>1500,"premature termination");
            client.Advance();
            Require(sim.mTick==tick && sim.mStopped && !lua_gettop(sim.mLua),
                    "stopped beat advanced simulation");
            return;
        }
        if (tick==100) {
            auto* strategy=sim.mArmies.at(1)->GetBrain()->GetStrategicManager();
            auto* base=strategy ? strategy->FindBase("INITIAL"):nullptr;
            Require(base && base->mState,"missing AI base");
            auto& s=*base->mState;
            Require(!s.mEngineers->mItems.empty() && !s.mFactories->mItems.empty() &&
                    !s.mFormations->mItems.empty(),"missing AI production jobs");
            std::printf("AI jobs %zu %zu %zu\n",s.mEngineers->mItems.size(),
                s.mFactories->mItems.size(),s.mFormations->mItems.size());
        }
        if (tick%100 || tick>1500) continue;
        std::map<std::string,int> finished;
        int working=0;
        for (auto& [id,e]:sim.mEntities->ArmyRange(1)) {
            auto* unit=e->AsUnit();
            if (!unit) continue;
            auto& name=unit->GetUnitBlueprint()->mBlueprintId;
            float progress=unit->mVariable.mUnknown64;
            if (unit->IsBeingBuilt()) {
                ++working;
                partial|=progress>0.f && progress<1.f;
            } else if (progress==1.f) ++finished[name];
            auto p=unit->GetPosition();
            std::printf("unit %d %08x %s %.9g %.9g %.9g %.9g\n",
                tick,id,name.c_str(),p.x,p.z,unit->mVariable.mUnknown1C[0],progress);
        }
        std::printf("army %d building %d",tick,working);
        for (auto& [name,count]:finished) std::printf(" %s=%d",name.c_str(),count);
        std::putchar('\n');
        if (tick==1500) {
            Require(partial && finished["ucb0001"] && finished["ucb0701"] && finished["ucb0702"],
                    "AI failed to complete a factory, mass extractor and generator");
            Require(finished["ucl0103"] || finished["ucm0141"] || finished["ucm0211"],
                    "AI failed to produce a mobile unit");
        }
    }
    Require(false,"AI match did not finish");
}

// Rendering and input stay on the window thread. Reuse the session
// loader's scoped task for jobs that own no renderer or simulation state.
// Without a window, fixtures use the direct synchronous entry points.
struct Loading {
    std::function<void(unsigned)> wait;
    LuaInitGroups* groups=nullptr;
    std::function<void()> mountMission;
    template<class Fn>
    void Run(const char* name,Fn fn) const {
        if (!wait) return fn(nullptr);
        WldLoadTask task(name,[&](CBackgroundTaskControl& control) { fn(&control); });
        task.Finish(wait);
        wait(0);
    }
};

inline int Run(bool ai,std::function<void(Sim&,freshproduction::LocalClient&)> checkpoint={},
               const char* gameData=nullptr,const char* shaders=nullptr,
               CD3DDeviceResources* devices=nullptr,bool checkOutcome=true,const Match* choice=nullptr,
               const std::function<void(LaunchInfoNew&)>& capture={},
               const std::function<int(RRuleGameRulesImpl&,CDiskWatchHost&)>& resume={},
               const std::function<std::unique_ptr<IClientManager>()>& connect={},
               const Loading& loading={},
               const std::function<std::string()>& scenarioMods={}) {
    SCM_RegisterReflection();
    SCA_RegisterReflection();
    CScmResourceFactory meshes(&ResourceManager::Get());
    CScaResourceFactory animations(&ResourceManager::Get());
    CDiskWatchHost watch;
    // Rendering fixtures can share their own device and its texture factories.
    // In either case registration precedes ResourceManager::Initialize so
    // SessionAssets can finish all DDS requests before the first frame.
    std::unique_ptr<CD3DDeviceResources> owned;
    if (!devices && (gameData || shaders)) {
        D3DResourceCalls calls;
        calls.watch=&watch;
        calls.read=DISK_CopyFile;
        calls.resources=&ResourceManager::Get();
        owned=std::make_unique<CD3DDeviceResources>(calls);
        devices=owned.get();
    }
    if (devices) devices->RegisterTextureFactories();
    bindtest::Entities host;
    // Only publish a complete search path. The loading movie and fonts
    // can still refer to the menu's current archive mounts during this work.
    auto fs=StockGameData::Open();
    loading.Run("Mount Game Data",[&](CBackgroundTaskControl*) {
        if (fs) return;
        fs=DISK_CreateFileSystem({},".");
        fs->AddSearchPath("data","/",true);
        for (auto name:{"bp.scd","lua.old","loc_US.scd","models.scd"}) fs->AddSearchPath(name,"/",false);
        // Rendering tests opt in to read-only game archives at the supplied path.
        // Keep the staged scenario, scripts and models first in the search order.
        if (gameData) {
            for (auto name:{"maps.scd","textures.scd","ui.scd","fonts.scd","z_diff1.scd","units.scd","props.scd","meshes.scd",
                           "env.scd","z_dlc1.scd","z_dlc1_map_shared.scd"}) {
                auto path=std::string(gameData)+"/"+name;
                fs->AddSearchPath(path.c_str(),"/",false);
            }
        }
        if (shaders) fs->AddSearchPath(shaders,"/",false);
    });
    DISK_SetFileSystem(std::move(fs));
    // The frontend may need the mounted campaign catalog and scenario
    // scripts to construct the launch. Keep its Lua VM on this thread.
    const auto mods=scenarioMods?scenarioMods():std::string{};
    std::unique_ptr<RRuleGameRulesImpl> rules;
    loading.Run("GameRules Loader",[&](CBackgroundTaskControl* task) {
        rules=RRuleGameRulesImpl::Create(mods,task,{&watch});
    });
    Require(rules!=nullptr,"rules failed to load");
    Errors errors;
    if (resume) {
        int result=resume(*rules,watch);
        Require(!errors.fatal,"loaded session failure");
        return result;
    }
    if (choice) choice->Validate(ai);
    LaunchInfoNew launch;
    const std::string terrain=choice?choice->Base()+".scmap":"/maps/sc2_mp_001/sc2_mp_001.scmap";
    const char* path=terrain.c_str();
    loading.Run("Preload Terrain",[&](CBackgroundTaskControl*) {
        launch.mMap=STIMap::LoadTerrain(path);
    });
    Require(launch.mMap!=nullptr,"missing map");
    launch.mUnknown6c=Moho::StockGameData::Language();
    launch.mRandomSeed=choice?choice->seed:73531;
    launch.mUnknown68=0;
    // GSMSessionDetail::BuildSources stores the timeout allowance in
    // the last source field. Only the index is a player number.
    // Preserve the unconfigured skirmish fixture's historical header.
    const bool peers=!ai && choice && choice->TwoHumans();
    const unsigned timeouts=peers?unsigned(choice->Timeouts()):0u;
    launch.mCommandSources.push_back({0,"Player 1",timeouts});
    if (!ai && (!choice || choice->sides.size()>1))
        launch.mCommandSources.push_back({1,"Player 2",peers?timeouts:1u});
    SimBoot boot;
    auto& sim=boot.State();
    SimInit init;
    init.mapName=path;
    boot.InitializeMap(launch,*rules,init);
    Players(launch,sim.mLua,ai,choice);
    SimSessionOptions opts;
    opts.watch=&watch;
    boot.SetupSession(launch,opts);
    if (choice) CheckMatch(sim,*choice);
    else CheckStart(sim);
    if (capture) capture(launch);
    PublishedScores scores;
    {
        auto speed=choice?choice->Option("GameSpeed"):std::string{};
        auto manager=connect?connect():nullptr;
        if (connect) Require(bool(manager),"missing local peer manager");
        freshproduction::LocalClient client(sim,std::move(manager),speed=="fast"?4:0,speed=="adjustable");
        client.launch=&launch;
        client.initialFrame=false;
        if (checkOutcome)
            client.observePublication=[&](const SimFrame& frame) { scores.Observe(frame); };
        if (checkpoint) checkpoint(sim,client);
        else {
            draw::Camera camera;
            auto start=Actor(sim,0).GetPosition();
            camera.SetViewport({0,0},{1366,768});
            camera.SetOrthographic(160,90,1,512);
            camera.SetLookAt({start.x,start.y+88,start.z},start,{0,0,-1});
            SIM_Control(sim).mCameras={camera};
            CSimDriver driver(client.send);
            UserCommandDB db(0);
            SimConsoleContext view;
            view.session=&driver;
            UserOrderContext orders(driver,db,view);
            orders.rules=sim.mRules;
            VisionDB vision(float(sim.mMap->Width()),float(sim.mMap->Height()));
            UserFrameReceiver receiver(orders,sim.mMap->Width(),sim.mMap->Height());
            receiver.vision=&vision;
            receiver.Player().clients=&client.clients;
            FrameCheck frames;
            // Keep the simulation's orthographic culling view fixed for the effect
            // comparisons. Advance the independent player view on the same beats.
            CameraImpl player(sim.mMap->Width(),sim.mMap->Height());
            player.playable=sim.mMap->PlayableArea();
            player.SetViewport({0,0},{1366,768});
            player.SetAngles(3.14159274f,0);
            player.goal=start;
            player.distance=80;
            player.SetTargetDistance(player.distance);
            SharedRandom visual(1550000000,777);
            player.AdvanceMouse(*sim.mMap,0);
            player.RefreshView(false,&visual);
            const auto rest=player.View().pose.position;
            int displaced=0,settled=0;
            client.onFrame=[&](const SimFrame& frame) {
                receiver.Apply(frame);
                driver.mBeat=frame.mBeat+1;
                frames.Consume(sim,frame,receiver);
                player.shake.Apply(frame);
                player.AdvanceMouse(*sim.mMap,.1f);
                player.RefreshView(false,&visual);
                auto offset=player.View().pose.position-rest;
                auto delta=offset.Dot(offset);
                Require(std::isfinite(delta),"nonfinite camera offset");
                if (player.shake.Elapsed()<player.shake.Source().mDuration) {
                    if (delta>.000001f) ++displaced;
                } else {
                    Require(delta<.000001f,"drifting camera after shake");
                    if (displaced && !settled) settled=frame.mTick;
                }
            };
            if (ai) Skirmish(sim,client);
            else {
                stockpower::Build(sim,*rules,client);
                Move(sim,client);
            }
            frames.Finish(sim,ai);
            if (ai) {
                std::printf("shake displaced %d settled %d\n",displaced,settled);
                Require(displaced && settled,"missing camera shake or recovery");
            }
            client.onFrame={};
        }
    }
    if (!checkOutcome) {
        // A live session can end at any point, including before the first score.
    } else if (ai && !checkpoint) Script(sim.mLua,R"lua(
        assert(ArmyBrains[1]:GetCurrentUnits(categories.COMMAND)==0)
        assert(ArmyBrains[1]:IsDefeated() and not ArmyBrains[2]:IsDefeated())
        assert(ArmyBrains[2]:GetCurrentUnits(categories.COMMAND)==1)
    )lua");
    else Script(sim.mLua,R"lua(
        assert(ArmyBrains[1]:GetCurrentUnits(categories.COMMAND)==1)
        assert(ArmyBrains[2]:GetCurrentUnits(categories.COMMAND)==1)
    )lua");
    if (checkOutcome) scores.Verify(sim.mLua);
    boot.DestroySession();
    std::printf("finished %d callback_errors %u fatal %u\n",sim.mTick,errors.count,errors.fatal);
    Require(!errors.fatal,"startup, shutdown or task failure");
    return 0;
}
} // namespace stockskirmish
