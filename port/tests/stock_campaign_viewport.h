#pragma once
#include "../src/moho/StockGameData.h"
#include "stock_campaign_launch.h"
#ifdef SC2_RECORD_CAMPAIGN
#include "stock_campaign_observer.h"
#include "../src/moho/LocalReplay.h"
#endif
#include "stock_tutorial_view.h"
#include "stock_play_cinematic.h"
#include "../src/moho/CameraLua.h"
#include "../src/moho/CameraStartup.h"
#include "../src/moho/SharedRandom.h"
#include "../src/moho/MauiFrame.h"
#include "../src/moho/MauiKeyCode.h"
#include "../src/moho/UIWorldView.h"
#include "../src/moho/UIWorldViewLua.h"
#include "../src/moho/UserSessionLua.h"
#include "../src/moho/WorldCursorLua.h"
#include "../src/moho/WorldViewTracking.h"
#include <cmath>
#include <optional>

namespace stockcampaign {
using namespace Moho;
using stockskirmish::Script;

inline void ClickButton(LaunchHost& host,ui::Scene& screen,const char* name) {
    auto* button=screen.Find(name);
    Require(button && button->visible && button->enabled,"campaign button");
    auto rect=button->rect;
    int x=(rect.x0+rect.x1)/2,y=(rect.y0+rect.y1)/2;
    Require(screen.Pick(x,y,false)==button,"campaign button hit test");
    MauiEvent mouse;
    mouse.keyCode=1;
    mouse.x=float(x);
    mouse.y=float(y);
    for (auto type:{MET_ButtonPress,MET_ButtonRelease}) {
        mouse.type=type;
        host.ui.ticks.Dispatch(*button,mouse);
    }
}

// Move through the same pointer recenter, capture and middle-button drag
// path as a PC view. The test's virtual desktop never moves a system cursor.
inline void Drag(CUIWorldView& viewport,WorldViewSession& session,WorldPointer::Point& pointer,int dx,int dy=0) {
    MauiEvent mouse;
    mouse.type=MET_ButtonPress;
    mouse.keyCode=2;
    mouse.x=float(pointer.x);
    mouse.y=float(pointer.y);
    viewport.HandleEvent(mouse);
    auto* drag=MAUI_GetDragger();
    Require(drag && session.pointer.active,"middle-drag capture");
    pointer.x+=dx;
    pointer.y+=dy;
    session.pointer.Update();
    mouse.type=MET_MouseMotion;
    mouse.x+=dx;
    mouse.y+=dy;
    drag->OnMove(mouse);
    mouse.type=MET_ButtonRelease;
    drag->OnRelease(mouse);
    MAUI_SetDragger(viewport.mRootFrame,nullptr,nullptr);
    Require(!session.pointer.active && !MAUI_GetDragger(),"middle-drag release");
}

// The off-screen viewport uses the campaign receiver and the player's
// normal input listener. Advance and DrawFrame are separate so a scripted
// mouse event can occur after the beat but before the panel OnFrame.
struct CampaignViewport {
    LaunchHost& host;
    const Mission& mission;
    stockworld::Session& view;
    CUIWorldView& viewport;
    WorldViewSession& session;
    WorldPointer::Point& pointer;
    UIWorldMeshBindings& meshes;
    CameraList& cameras;
    CMauiFrame& root;
    bool& space;
    int frames=0,ready=0,firstDialogue=0,firstObjective=0,active=0,updates=0;
    // Camera shake affects the terrain point under the mouse. Keep its
    // visual stream repeatable and separate from the simulation seed.
    SharedRandom visual{1550000000,777};

    void Advance() {
        view.client.Advance();
        auto& camera=viewport.CurrentCamera();
        auto area=view.sim.mMap->PlayableArea();
        auto old=camera.playable;
        if (old.x0!=area.x0 || old.y0!=area.y0 || old.x1!=area.x1 || old.y1!=area.y1) {
            camera.playable=area;
            camera.ClampFocus();
        }
        cameras.Advance(*view.sim.mMap,1,.1f,nullptr,false,&visual);
    }
    void DrawFrame() {
        root.OnFrame(.1f);
        Require(!view.sim.mStopped && !lua_gettop(view.sim.mLua) && !lua_gettop(view.L),"campaign frame");
    }
    void Step() {
        Advance();
        DrawFrame();
    }
    UserUnit* Commander() {
        auto* S=view.sim.mLua;
        Require(!gpg::LoadLuaChunk(S,"return ScenarioInfo.PLAYER_CDR:GetEntityId()","@commander") &&
                !lua_pcall(S,0,1,0) && lua_isnumber(S,-1),"missing campaign commander");
        EntId id{unsigned(lua_tointeger(S,-1))};
        lua_pop(S,1);
        auto* commander=view.receiver.FindUnit(id);
        Require(commander && !commander->mDead && commander->mBlueprint &&
                commander->mBlueprint->mBlueprintId==mission.commander,"campaign player commander");
        return commander;
    }
};

using PlayCampaign=void (*)(CampaignViewport&);

inline void PlayCampaignMap(LaunchHost& host,SessionLaunch& launch,RRuleGameRulesImpl& rules,
                            CDiskWatchHost& watch,const Mission& mission,PlayCampaign run,int clientHeight=720) {
    const bool tutorial=std::string(mission.faction)=="Tutorial";
    stockskirmish::Errors errors;
    unsigned podCallbacks=0;
    auto& info=*launch.mInfo->AsNew();
#ifdef SC2_RECORD_CAMPAIGN
    LocalReplayRecording capture;
    Require(capture.Capture(info,launch.mName),"missing campaign recording header");
#endif
    const auto scenario=info.mScenarioInfo;
    const auto teams=info.mTeamInfo;
    info.mMap=STIMap::LoadTerrain(launch.mName.c_str());
    Require(bool(info.mMap),"load campaign terrain");
    info.mUnknown6c=Moho::StockGameData::Language();
    SimBoot boot;
    SimInit init;
    init.groups=&host.groups;
    init.mapName=launch.mName.c_str();
    SimSessionOptions options;
    options.watch=&watch;
    boot.Launch(info,rules,init,options);
    auto& sim=boot.State();
    Require(!errors.count && !sim.mTick && sim.mArmies.size()==mission.armies,"campaign initialization");
    Require(info.mScenarioInfo==scenario && info.mTeamInfo==teams,"campaign launch data changed");
    Script(sim.mLua,R"lua(
        assert(not UIGetTransitionToGame())
        assert(Scenario and Scenario.Armies and Scenario.MasterChain._MASTERCHAIN_.Markers)
        assert(ScenarioInfo.type=='campaign')
    )lua");
    Script(sim.mLua,"assert(not ScenarioInfo.Options.NoNIS)");
    {
        freshproduction::LocalClient client(sim,std::move(launch.mClients));
        client.launch=&info;
        client.initialFrame=false;
#ifdef SC2_RECORD_CAMPAIGN
        Require(capture.Start("Route.SC2Replay",client.decoder),"could not start campaign recording");
        ObserveRoute(sim.mLua);
#endif
        stockworld::Session view(sim,client,&host.prefs);
        CTaskStage tasks;
        CampaignUnits units(view);
        UIWorldMeshBindings meshes(view.groups);
        meshes.context.rules=sim.mRules;
        UserSessionLuaBindings clocks(view.groups,view.orders);
        auto& cameras=CameraList::Get();
        draw::ViewportList views;
        WorldViewSession session{view.orders,view.services,cameras,views};
        WorldPointer::Point pointer{640,clientHeight/2};
        session.pointer.read=[&] { return pointer; };
        session.pointer.move=[&](WorldPointer::Point p) { pointer=p; };
        session.pointer.window=[clientHeight](unsigned) { return gpg::Rect2i{0,0,1280,clientHeight}; };
        session.receiver=&view.receiver;
        bool space=false;
        view.keyboard.windows={{1,1}};
        view.keyboard.foreground=1;
        view.keyboard.keyState=[&](int key) -> std::int16_t {
            return space && key==MKEY_SPACE?-32768:0;
        };
        session.keys=&view.keyboard;
        session.time=[&] { return GameTimeSource::Frame{view.receiver.tick,view.receiver.fraction}; };
        view.frameServices.cameras=&cameras;
        view.services.map=sim.mMap;
        view.services.resources=sim.mResources;
        view.services.buildTemplate=&view.buildTemplate;
        view.services.checkPlacement=true;
        stockplay::PlayerLayers layers;
        PlayerHooks hooks;
        hooks.beforeInit=[&](lua_State* L) {
            RegisterCameraMethods(L,cameras,&view.orders.entities);
        };
        // Retain the supplied modules before the off-screen panel list is
        // installed. Both NIS moves and playable-area requests run in Lua.
        hooks.afterInit=[&](lua_State* L) {
            Script(L,R"lua(
                stockLazy=import('/lua/system/lazyvar.lua')
                stockCamera=import('/lua/system/CameraDefaults.lua')
                stockHandler=import('/lua/user/UserCamera.lua')
            )lua");
            layers.Initialize(L);
            layers.frame->SetSize(1280,clientHeight);
        };
        ConfigurePlayer(host,view,tasks,hooks);
        auto* L=view.L;
        units.Bind(true);
        layers.Bind(L);
        if (tutorial) ConfigureTutorialView(L,cameras);
        Script(L,R"lua(
            local previous=import
            function import(name)
                local n=string.lower(name)
                if n=='/lua/system/lazyvar.lua' then return stockLazy end
                if n=='/lua/system/cameradefaults.lua' then return stockCamera end
                if n=='/lua/user/usercamera.lua' then return stockHandler end
                return previous(name)
            end
            previous('/lua/user/usercamera.lua').ProcessCameraRequests=stockHandler.ProcessCameraRequests
            layer={}
        )lua");
        MAUI_RegisterWorldViewMethods(L,session);
        auto table=[&](const char* name) {
            lua_getglobal(L,name);
            LuaObject value(L,-1);
            lua_pop(L,1);
            return value;
        };
        auto& root=*layers.frame;
        // Give the real viewport ownership before construction. Its primary
        // input listener routes selection changes to the campaign user VM.
        view.view.world=nullptr;
        CUIWorldView viewport(table("layer"),root,session,"WorldCamera",0,false,"");
        Require(view.view.world==&viewport.input,"campaign primary viewport");
        viewport.input.selection.scene=&view.receiver.Scene();
        WorldCursorLua cursor(viewport,viewport.input,viewport.world,view.services,viewport.cursor,&view.orders);
        viewport.mLeft.Set(0);viewport.mTop.Set(0);
        viewport.mRight.Set(1280);viewport.mBottom.Set(clientHeight);
        viewport.mWidth.Set(1280);viewport.mHeight.Set(clientHeight);
        auto& camera=viewport.CurrentCamera();
        // Match the rendered runner's initial focus and both time sources.
        // The game clock is installed when the native view creates the camera.
        if (tutorial) {
            const auto start=sim.mArmies.at(view.view.army)->GetStartPosition();
            gpg::Vector3 center{start.x,sim.mMap->SurfaceHeight(start.x,start.y),start.y};
            ConfigureWorldCamera(camera,*sim.mMap,{0,0},{1280,float(clientHeight)},&center,55);
        } else ConfigureCampaignCamera(camera,*sim.mMap,{0,0},{1280,float(clientHeight)});
        camera.clocks[0]=std::make_unique<GameTimeSource>(session.time);
        cameras.Defaults().Load(L,camera,"/lua/system/CameraDefaults.lua","CurrentCameraDefaults",&cameras);
        Require(lua_gettop(L)==0,"player stack after camera setup");
        Script(L,R"lua(
            layer.Project=moho.UIWorldView.Project
            assert(GetCamera('WorldCamera'),'missing camera')
            assert(SyncPlayableRect,'missing rectangle')
            assert(layer.Project,'missing projector')
        )lua");
        Script(L,("assert(layer.Width()==1280 and layer.Height()=="+std::to_string(clientHeight)+")").c_str());
        if (tutorial) Script(L,"assert(import('/lua/ui/game/worldview.lua').viewLeft==world and world.Width()==1280)");
        CampaignViewport play{host,mission,view,viewport,session,pointer,meshes,cameras,root,space};
        client.onFrame=[&](const SimFrame& frame) {
            ++play.frames;
            Require(frame.mTick==sim.mTick && frame.mTick==play.frames,"missing campaign frame");
            if (play.frames==1) {
                std::printf("first frame %zu units %zu entities %zu armies\n",frame.mNewUnits.size(),
                            frame.mNewEntities.size(),frame.mNewArmies.size());
                Require(frame.mNewUnits.size()==mission.firstUnits && frame.mNewEntities.size()==mission.firstEntities &&
                        frame.mNewArmies.size()==mission.armies && !frame.mSync.empty(),"first publication");
            }
            view.receiver.Apply(frame);
            // Both C06 movies issue a selection request for a foreign
            // escape pod. Verify its type and timing before accepting the
            // corresponding protected UserSync error.
            if (auto request=units.TakeForeignSelectionError()) {
                auto& pod=stockskirmish::Actor(sim,request->value);
                const auto& id=pod.GetUnitBlueprint()->mBlueprintId;
                Require(std::string(mission.id)=="SC2_CA_C06" && !errors.fatal &&
                        errors.count==podCallbacks+1 && !view.driver.mSelection.Contains(request->value),
                        "unexpected foreign selection");
                if (!podCallbacks) {
                    Require(frame.mTick==4 && id=="uim0001" && view.orders.Selected().empty(),
                            "opening escape pod");
                } else {
                    Require(podCallbacks==1 && id=="ucm0001","victory escape pod");
                    Script(sim.mLua,"assert(ScenarioInfo.VictoryStarted and ScenarioInfo.S1_obj10.Complete)");
                }
                ++podCallbacks;
                std::printf("unavailable enemy escape pod %u tick %d\n",request->value,frame.mTick);
            }
            if (lua_gettop(L)) {
                auto* message=lua_tostring(L,-1);
                throw std::runtime_error(message?message:"unbalanced player stack");
            }
            tasks.Tick();
            view.state.Tick();
            view.driver.mBeat=frame.mBeat+1;
            if (!frame.mSync.empty()) {
                // UserFrameServices already decoded this packet into the user VM.
                lua_getglobal(L,"Sync");
                Require(lua_istable(L,-1),"missing published sync table");
                auto field=[L](const char* key) {
                    lua_getfield(L,-1,key);
                    const int value=lua_isnil(L,-1)?-1:lua_toboolean(L,-1);
                    lua_pop(L,1);
                    return value;
                };
                if (!play.firstDialogue && field("PlayMFDMovie")==1) play.firstDialogue=play.frames;
                if (field("ObjectivesUpdateTable")==1) ++play.updates;
                if (field("DeactivateUI")==0 && !play.active) play.active=play.frames;
                const bool permit=field("LoadAllowPlayerReady")==1;
                lua_pop(L,1);
                if (permit) {
                    Require(!play.ready && host.screen.enabled && host.screen.ready && !host.screen.completed,
                            "wrong loading prompt state");
                    auto* panel=host.screen.panel;
                    auto* group=panel?panel->Find("g_load_complete"):nullptr;
                    Require(group && group->visible,"missing continue prompt");
                    host.Click(*panel,"PlayerReady");
                    Require(host.screen.completed,"loading action ignored");
                    Script(L,"assert(UIGetTransitionToGame())");
                    host.screen.Shutdown();
                    play.ready=play.frames;
                }
            }
            if (!play.firstObjective && !view.objectives.items.empty()) play.firstObjective=play.frames;
            host.movie.Update();
            Require(view.receiver.tick==play.frames && errors.count==podCallbacks,"campaign callback failure");
        };
        run(play);
#ifdef SC2_RECORD_CAMPAIGN
        Require(capture.Finish(),"could not finish campaign recording");
        std::printf("SC2RECORDED %u\n",capture.Beats());
#endif
        Require(errors.count==podCallbacks && podCallbacks==(std::string(mission.id)=="SC2_CA_C06"?2u:0u),
                "campaign callbacks");
        if (tutorial) {
            Script(L,"playerSync.clearMarkers()");
            Require(!meshes.Size(),"tutorial marker cleanup");
        }
        WorldViewTracking::Get().Reset();
    }
    boot.DestroySession();
    Require(errors.count==podCallbacks,"campaign shutdown");
}

inline int RunCampaignMap(const char* gameData,const Mission& mission,unsigned previous,
                          void (*start)(LaunchHost&),PlayCampaign play,std::optional<unsigned> seed={},
                          int clientHeight=720) {
    return RunHosted(gameData,mission,false,previous,start,
        [&](LaunchHost& host,SessionLaunch& launch,RRuleGameRulesImpl& rules,CDiskWatchHost& watch) {
            // The campaign menu clock alone does not set the simulation seed.
            // Apply any explicit test seed before SimBoot reads the launch data.
            if (seed) {
                auto& info=*launch.mInfo->AsNew();
                info.mRandomSeed=*seed;
                std::printf("campaign viewport %s seed %u\n",mission.id,info.mRandomSeed);
            }
            PlayCampaignMap(host,launch,rules,watch,mission,play,clientHeight);
        });
}
} // namespace stockcampaign
