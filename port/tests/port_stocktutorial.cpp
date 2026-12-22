#include "stock_campaign_native.h"
#include "stock_campaign_user.h"
#include <cmath>

#include "../src/moho/CameraLua.h"
#include "../src/moho/MauiFrame.h"
#include "../src/moho/MauiControlLua.h"
#include "../src/moho/UIWorldView.h"
#include "../src/moho/UIWorldViewLua.h"
#include "../src/moho/UserSessionLua.h"
#include "../src/moho/WorldViewTracking.h"

namespace {
using namespace Moho;
using namespace stockcampaign;
using stockskirmish::Script;

void DismissTip(LaunchHost& host) {
    auto* button=host.dialog.Current()->Find("b_1_1");
    Require(button && button->visible && button->enabled,"tutorial OK button");
    for (const auto& group:button->events) for (const auto& action:group.second) {
        if (action.name!="DialogButton1Press") continue;
        MauiEvent event;
        event.type=EMauiEventType(group.first);
        event.keyCode=1;
        event.x=float((button->rect.x0+button->rect.x1)/2);
        event.y=float((button->rect.y0+button->rect.y1)/2);
        // UIDialog::Dispatch always returns false, including on a valid click.
        host.ui.actions.Dispatch(*button,event,action.name.c_str(),action.argument.c_str());
        Require(!host.dialog.IsOpen(),"tutorial OK response");
        return;
    }
    throw std::runtime_error("missing tutorial OK action");
}

// Move through the same pointer recenter, capture and middle-button drag
// path as a PC view. The test's virtual desktop never moves a system cursor.
void Drag(CUIWorldView& viewport,WorldViewSession& session,WorldPointer::Point& pointer,int dx) {
    MauiEvent mouse;
    mouse.type=MET_ButtonPress;
    mouse.keyCode=2;
    mouse.x=float(pointer.x);
    mouse.y=float(pointer.y);
    viewport.HandleEvent(mouse);
    auto* drag=MAUI_GetDragger();
    Require(drag && session.pointer.active,"middle-drag capture");
    pointer.x+=dx;
    session.pointer.Update();
    mouse.type=MET_MouseMotion;
    mouse.x+=dx;
    drag->OnMove(mouse);
    mouse.type=MET_ButtonRelease;
    drag->OnRelease(mouse);
    MAUI_SetDragger(viewport.mRootFrame,nullptr,nullptr);
    Require(!session.pointer.active && !MAUI_GetDragger(),"middle-drag release");
}

void Play(LaunchHost& host,SessionLaunch& launch,RRuleGameRulesImpl& rules,CDiskWatchHost& watch,
          const Mission& mission) {
    stockskirmish::Errors errors;
    auto& info=*launch.mInfo->AsNew();
    const auto scenario=info.mScenarioInfo;
    const auto teams=info.mTeamInfo;
    info.mMap=STIMap::LoadTerrain(launch.mName.c_str());
    Require(bool(info.mMap),"load campaign terrain");
    info.mUnknown6c="us";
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
        stockworld::Session view(sim,client);
        CTaskStage tasks;
        UIWorldMeshBindings meshes(view.groups);
        meshes.context.rules=sim.mRules;
        UserSessionLuaBindings clocks(view.groups,view.orders);
        CameraList cameras;
        draw::ViewportList views;
        WorldViewSession session{view.orders,view.services,cameras,views};
        WorldPointer::Point pointer{640,360};
        session.pointer.read=[&] { return pointer; };
        session.pointer.move=[&](WorldPointer::Point p) { pointer=p; };
        session.pointer.window=[](unsigned) { return gpg::Rect2i{0,0,1280,720}; };
        session.receiver=&view.receiver;
        session.time=[&] { return GameTimeSource::Frame{view.receiver.tick,view.receiver.fraction}; };
        view.frameServices.cameras=&cameras;
        view.services.map=sim.mMap;
        view.services.resources=sim.mResources;
        PlayerHooks hooks;
        hooks.beforeInit=[&](lua_State* L) {
            RegisterCameraMethods(L,cameras,&view.orders.entities);
        };
        // Retain the supplied modules before the off-screen panel list is
        // installed. Both NIS moves and playable-area requests run in Lua.
        hooks.afterInit=[](lua_State* L) {
            Script(L,R"lua(
                stockLazy=import('/lua/system/lazyvar.lua')
                stockCamera=import('/lua/system/CameraDefaults.lua')
                stockHandler=import('/lua/user/UserCamera.lua')
            )lua");
        };
        ConfigurePlayer(host,view,tasks,hooks);
        auto* L=view.L;
        ConfigureTutorial(L);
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
            top={}
            layer={}
        )lua");
        MauiControlLua controls{L};
        MAUI_RegisterWorldViewMethods(L,session);
        auto table=[&](const char* name) {
            lua_getglobal(L,name);
            LuaObject value(L,-1);
            lua_pop(L,1);
            return value;
        };
        CMauiFrame root(table("top"));
        if (lua_gettop(L)==1 && lua_isnil(L,-1)) lua_pop(L,1);
        CUIWorldView viewport(table("layer"),root,session,"WorldCamera",0,false,"");
        view.view.world=&viewport.input;
        viewport.mLeft.Set(0);viewport.mTop.Set(0);
        viewport.mRight.Set(1280);viewport.mBottom.Set(720);
        viewport.mWidth.Set(1280);viewport.mHeight.Set(720);
        auto& camera=viewport.CurrentCamera();
        camera.SetViewport({0,0},{1280,720});
        Require(lua_gettop(L)==0,"player stack after camera setup");
        Script(L,R"lua(
            layer.Project=moho.UIWorldView.Project
            import('/lua/ui/game/worldview.lua').viewLeft=layer
            assert(layer.Width()==1280 and layer.Height()==720)
            assert(GetCamera('WorldCamera'),'missing camera')
            assert(SyncPlayableRect,'missing rectangle')
            assert(layer.Project,'missing projector')
        )lua");
        int frames=0,ready=0,firstDialogue=0,firstObjective=0,active=0;
        int updates=0;
        client.onFrame=[&](const SimFrame& frame) {
            ++frames;
            Require(frame.mTick==sim.mTick && frame.mTick==frames,"missing campaign frame");
            if (frames==1) {
                std::printf("first frame %zu units %zu entities %zu armies\n",frame.mNewUnits.size(),
                            frame.mNewEntities.size(),frame.mNewArmies.size());
                Require(frame.mNewUnits.size()==mission.firstUnits && frame.mNewEntities.size()==mission.firstEntities &&
                        frame.mNewArmies.size()==mission.armies && !frame.mSync.empty(),"first publication");
            }
            view.receiver.Apply(frame);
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
                if (!firstDialogue && field("PlayMFDMovie")==1) firstDialogue=frames;
                if (field("ObjectivesUpdateTable")==1) ++updates;
                if (field("DeactivateUI")==0 && !active) active=frames;
                const bool permit=field("LoadAllowPlayerReady")==1;
                lua_pop(L,1);
                if (permit) {
                    Require(!ready && host.screen.enabled && host.screen.ready && !host.screen.completed,
                            "wrong loading prompt state");
                    auto* panel=host.screen.panel;
                    auto* group=panel?panel->Find("g_load_complete"):nullptr;
                    Require(group && group->visible,"missing continue prompt");
                    host.Click(*panel,"PlayerReady");
                    Require(host.screen.completed,"loading action ignored");
                    Script(L,"assert(UIGetTransitionToGame())");
                    host.screen.Shutdown();
                    ready=frames;
                }
            }
            if (!firstObjective && !view.objectives.items.empty()) firstObjective=frames;
            host.movie.Update();
            Require(view.receiver.tick==frames && !errors.count,"campaign callback failure");
        };
        int firstMarker=0,completed=0,next=0,drags=0;
        float origin=0;
        const auto& list=view.objectives.items;
        while (frames<850 && !next) {
            client.Advance();
            cameras.Advance(*sim.mMap,1,.1f);
            if (frames==386) {
                Require(ready==1 && firstDialogue==4 && firstObjective==376 && active==377,"opening event order");
                Require(list.size()==1 && list[0]->title.find(mission.objective)==0 &&
                        list[0]->progress=="(0/12)" && list[0]->complete=="incomplete","Pan and Scan");
                Require(host.dialog.IsOpen() && meshes.Size()==12,"tutorial prompt and markers");
                origin=camera.Focus().x;
                Require(std::abs(origin-433)<.1f && std::abs(camera.Distance()-50)<.1f,"opening camera move");
                DismissTip(host);
                Script(sim.mLua,"assert(ScenarioInfo.Obj_CameraPan.Active and not ScenarioInfo.Obj_CameraRotate)");
            }
            if (frames>=415 && frames<=525 && frames%10==5) {
                Require(!completed && !host.dialog.IsOpen() && !camera.IsNISMode(),"pan input timing");
                Drag(viewport,session,pointer,frames<455?240:-240);
                ++drags;
            }
            // The stock tutorial projects the hidden meshes against the real
            // world camera. Its Lua code decides when to send a marker callback.
            Script(L,"if playerSync.markerGroup then playerSync.markerGroup:OnFrame(.1) end");
            Require(!sim.mStopped && !lua_gettop(sim.mLua) && !lua_gettop(L),"campaign stack or simulation stopped");
            if (list.empty()) continue;
            auto& pan=*list.front();
            if (!firstMarker && pan.progress=="(1/12)") {
                Require(drags>=2 && camera.Focus().x<origin-10 && meshes.Size()==11,"first visible marker");
                Require(pan.complete=="incomplete","premature objective completion");
                firstMarker=frames;
            }
            if (!completed && pan.complete=="complete") {
                Require(firstMarker && firstMarker<frames && camera.Focus().x>origin+20 &&
                        pan.progress=="(2/12)" && meshes.Size()==10,"second visible marker");
                Script(sim.mLua,"assert(not ScenarioInfo.Obj_CameraPan.Active)");
                completed=frames;
            }
            if (list.size()==2 && host.dialog.IsOpen()) {
                Require(completed && completed<frames && meshes.Size()==13,"next lesson marker set");
                Require(list[1]->title.find("<LOC SCENARIO_0503>")==0 && list[1]->progress=="(0/3)" &&
                        list[1]->complete=="incomplete","Spin Me Round");
                Script(sim.mLua,"assert(ScenarioInfo.Obj_CameraRotate.Active and not ScenarioInfo.Obj_CameraPan.Active)");
                next=frames;
            }
        }
        Require(next && updates>=3 && !errors.count,"tutorial progress");
        std::printf("middle drags %d, marker %d, complete %d, next lesson %d\n",drags,firstMarker,completed,next);
        for (const auto& entry:list) std::printf("%s %s %s\n",entry->title.c_str(),
                                               entry->progress.c_str(),entry->complete.c_str());
        Script(L,"playerSync.clearMarkers()");
        Require(!meshes.Size(),"tutorial marker cleanup");
        WorldViewTracking::Get().Reset();
        view.view.world=nullptr;

    }
    boot.DestroySession();
    Require(!errors.count,"campaign shutdown");
}
} // namespace

int main(int argc,char** argv) {
    if (argc!=2) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        const Mission& mission=Lookup("SC2_CA_TUT_01");
        // Supplying gameData registers the texture factories used by session prefetch.
        // No renderer or physical device is attached, even for full map archives.
        int result=stockskirmish::Run(true,{},argv[1],nullptr,nullptr,false,nullptr,{},
            [&](RRuleGameRulesImpl& rules,CDiskWatchHost& watch) {
                for (const auto* archive:{"projectiles.scd","effects.scd"}) {
                    auto path=std::string(argv[1])+"/"+archive;
                    DISK_GetFileSystem()->AddSearchPath(path.c_str(),"/",false);
                }
                LaunchHost host;
                auto pending=host.Start(mission,false);
                Play(host,*pending,rules,watch,mission);
                return 0;
            });
        if (!result) std::printf("stocktutorial passed %s\n",mission.id);
        return result;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"stocktutorial: %s\n",e.what());
        return 1;
    }
}
