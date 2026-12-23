#pragma once
#include "stock_campaign_native.h"
#include "stock_campaign_user.h"
#include "../src/moho/CameraList.h"
#include "../src/moho/CameraLua.h"
#include "../src/moho/CameraStartup.h"
#include "../src/moho/TransmissionView.h"
#include <cmath>

namespace stockcampaign {
// As in the rendered campaign player, bind simulation camera queries
// before starting the scenario. The user VM owns the camera methods.
struct OpeningQueries final : CScrLuaInitForm {
    explicit OpeningQueries(LuaInitGroup& group) :CScrLuaInitForm(group,"CameraQueries","<global>","") {}
    void Apply(lua_State* L) const override { RegisterCameraSimQueries(L,CameraList::Get()); }
};

struct Opening {
    stockworld::Session& view;
    CameraList& cameras=CameraList::Get();
    CameraImpl controller;
    std::unique_ptr<ui::TransmissionView> pip;
    int firstDialogue=0,movies=0,requests=0;
    int visible=0,lines=0,voices=0,preloads=0,evictions=0;
    explicit Opening(stockworld::Session& session)
        :view(session),controller(session.sim.mMap->Width(),session.sim.mMap->Height()) {
        auto& map=*view.sim.mMap;
        auto p=view.sim.mArmies.at(view.view.army)->GetStartPosition();
        gpg::Vector3 center{p.x,map.SurfaceHeight(p.x,p.y),p.y};
        ConfigureWorldCamera(controller,map,{0,0},{1366,768},&center,55);
        auto frame=[this] { return GameTimeSource::Frame{view.receiver.tick,view.receiver.fraction}; };
        controller.InstallClocks(frame);
        controller.clocks[0]=std::make_unique<GameTimeSource>(frame);
        controller.tracking.bounds=[this](const UserUnit& unit,draw::Box3f& box) {
            return view.receiver.ModelBounds(unit,box);
        };
        controller.tracking.pose=[this](const UserEntity& e,float fraction,int bone) {
            return view.receiver.Interpolate(e,fraction,bone);
        };
        controller.tracking.setCursor=[this](gpg::Vector3 p) {view.view.cursor=p;};
        view.input.camera=&controller;
        view.frameServices.cameras=&cameras;
        view.services.map=&map;
        view.services.resources=view.sim.mResources;
        view.camera=controller.View();
    }
    ~Opening() {
        pip.reset();
        cameras.Remove(controller);
        view.input.camera=nullptr;
        view.frameServices.cameras=nullptr;
    }
    void Configure(LaunchHost& host,CTaskStage& tasks) {
        PlayerHooks hooks;
        hooks.beforeInit=[this](lua_State* L) {
            RegisterCameraMethods(L,cameras,&view.orders.entities);
            controller.tracking.name="WorldCamera";
            controller.SetStickStrength(1.f);
            controller.Initialize(CameraLuaFactory().Get(L));
            cameras.Add(controller);
        };
        hooks.afterInit=[this](lua_State* L) {
            Script(L,R"lua(
                stockLazy=import('/lua/system/lazyvar.lua')
                stockCamera=import('/lua/system/CameraDefaults.lua')
                stockHandler=import('/lua/user/UserCamera.lua')
            )lua");
            Require(cameras.Defaults().Load(L,controller,"/lua/system/CameraDefaults.lua",
                                              "CurrentCameraDefaults",&cameras),"camera defaults");
        };
        ConfigurePlayer(host,view,tasks,hooks);
        Script(view.L,R"lua(
            local previous=import
            function import(name)
                local n=string.lower(name)
                if n=='/lua/system/lazyvar.lua' then return stockLazy end
                if n=='/lua/system/cameradefaults.lua' then return stockCamera end
                if n=='/lua/user/usercamera.lua' then return stockHandler end
                return previous(name)
            end
            previous('/lua/user/usercamera.lua').ProcessCameraRequests=stockHandler.ProcessCameraRequests
            assert(GetCamera('WorldCamera'))
        )lua");
    }
    // Use the native panel and script events, with no audio device,
    // graphics device or wall-clock waits in this off-screen check.
    void Load(ui::ScenePainter& painter) {
        pip=std::make_unique<ui::TransmissionView>(view.L,painter,nullptr);
        if (!pip->Load(1366,768)) throw std::runtime_error(pip->Error());
        auto& audio=pip->Services();
        audio.start=[](auto request) { request(); return [] { return true; }; };
        audio.preload=[this](const char* path) {
            Require(path && *path,"missing transmission preload");
            ++preloads;
        };
        audio.evict=[this](const char*) { ++evictions; };
        audio.acquire=[this](const char* cue,SoundHandle&) {
            const auto& line=pip->State();
            if (!firstDialogue) firstDialogue=view.sim.mTick;
            Require(cue && *cue && std::isfinite(line.remaining),"invalid transmission");
            std::printf("dialogue %d %.3f %s %s\n",view.sim.mTick,line.remaining,cue,line.Path().c_str());
            return true;
        };
        audio.play=[this](SoundHandle&) { ++voices; };
        pip->Register();
    }
    void Tick() {
        auto* L=view.L;
        lua_getglobal(L,"Sync");
        if (lua_istable(L,-1)) {
            lua_getfield(L,-1,"CameraRequests");
            if (lua_istable(L,-1)) requests+=int(lua_objlen(L,-1));
            lua_pop(L,1);
            lua_getfield(L,-1,"PlayMovies");
            if (!lua_isnil(L,-1)) {
                Require(lua_type(L,-1)==LUA_TSTRING,"invalid cinematic path");
                std::printf("cinematic %s\n",lua_tostring(L,-1));
                ++movies;
            }
            lua_pop(L,1);
        }
        lua_pop(L,1);
        pip->Tick(.1f);
        if (pip->Visible()) {
            ++visible;
            if (!pip->State().text.lines.empty()) ++lines;
        }
        controller.playable=view.sim.mMap->PlayableArea();
        cameras.Advance(*view.sim.mMap,0,.1f);
        view.camera=controller.View();
        Require(std::isfinite(controller.EyeRange()),"camera range");
    }
    // DialogNoWait can queue lines that play after control returns.
    // Observe the game's own queue, including its asynchronous replies.
    bool Pending() const {
        auto* L=view.sim.mLua;
        lua_getglobal(L,"ScenarioInfo");
        lua_getfield(L,-1,"DialogueQueue");
        bool pending=lua_istable(L,-1) && lua_objlen(L,-1);
        lua_pop(L,2);
        return pending;
    }
    void Verify(LaunchHost& host,int ready) const {
        std::printf("opening dialogue %d camera %d movies %d voices %d visible %d lines %d preload %d evict %d\n",
                    firstDialogue,requests,movies,voices,visible,lines,preloads,evictions);
        Require(firstDialogue>ready && voices && visible && lines && preloads && evictions &&
                pip->Error().empty(),"campaign transmissions");
        Require(requests && !host.movie.Active(),"incomplete opening camera or movie");
        Require(!Pending(),"campaign dialogue queue did not drain");
        Script(view.sim.mLua,R"lua(
            assert(ScenarioInfo.PartNumber==1)
            assert(ScenarioInfo.DialogueFinished and ScenarioInfo.CurrentDialogID>0)
            for n=1,ScenarioInfo.CurrentDialogID do
                assert(ScenarioInfo.DialogueFinished['DIALOG_ID_'..n])
            end
        )lua");
    }
};
} // namespace stockcampaign
