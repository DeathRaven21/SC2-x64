#pragma once
#include "stock_campaign_user.h"
#include "stock_play_cinematic.h"
#include "stock_play_results.h"
#include "../src/moho/UserSessionLua.h"
#include "../src/moho/TransmissionView.h"
#include "stock_play_frontend.h"
#include "../src/moho/UIDialogLua.h"

namespace stockplay {
// The simulation and player VMs share the menu's loading and video signals.
// The game creates its own mission objectives and dialog requests in Sync.
struct CampaignPlayer {
    stockworld::Session& s;
    MenuLaunchState& menu;
    LoadingDialog& bridge;
    stockfrontend::Context& ctx;
    LuaInitGroups& groups;
    CommandLine& command;
    std::unique_ptr<MatchLoading>& loading;
    bool test;
    CTaskStage tasks;
    UserSessionLuaBindings clocks{s.groups,s.orders};
    Controls* controls=nullptr;
    UIWorldMeshBindings meshes{s.groups};
    DialogHost tips;
    UIDialog dialog{tips};
    UIDialogLua feedback{dialog,{},{},{}};
    WindowMovie video;
    CampaignLayers layers;
    CampaignResults results{s,ctx};
    const ui::Element* hover=nullptr;
    const ui::Element* pressed=nullptr;
    ui::ScenePainter painter{menu.textures.device};
    std::unique_ptr<ui::TransmissionView> pip;
    LuaInitGroups timing;
    MovieDurationBinding duration{timing,&video.system};
    std::unique_ptr<ui::SceneMovie> clip;
    MoviePlayback& movie;
    stockworld::Session::Mission setup;
    int readyTick=0;
    unsigned transmissions=0,movieFrames=0;
    bool nis=false;
    bool inactive=false,locked=false;

    CampaignPlayer(stockworld::Session& session,MenuLaunchState& state,
                   std::unique_ptr<MatchLoading>& current)
        :s(session),menu(state),bridge(menu.dialog),ctx(menu.context),groups(bridge.groups),
         command(ctx.command),loading(current),test(current->test),movie(bridge.playback) {
        setup.initialize=[this] { Initialize(); };
        setup.tick=[this] { Tick(); };
        setup.commander=[this] { return Commander(); };
    }
    ~CampaignPlayer() {
        results.Shutdown();
        pip.reset();
        if (movie.Initialized()) movie.Shutdown();
        if (dialog.Initialized()) dialog.Shutdown();
        ctx.ui.movie={};
        clip.reset();
        video.system.runtime.Shutdown();
    }
    UserUnit* Commander() const {
        for (auto& entry:s.orders.entities) {
            auto* unit=dynamic_cast<UserUnit*>(entry.second);
            if (!unit || unit->mDead || !unit->mBlueprint ||
                ((unit->mId.value>>20)&255)!=s.view.army) continue;
            const auto& id=unit->mBlueprint->mBlueprintId;
            if (id=="uul0001" || id=="ucl0001" || id=="uil0001") return unit;
        }
        return nullptr;
    }
    void Initialize() {
        meshes.context.rules=s.sim.mRules;
        tips.load=[this](const char* alias,const char* path) { return ctx.ui.stack.Load(alias,path); };
        tips.remove=[this](const char* alias) { ctx.ui.stack.Remove(alias); };
        tips.raise=[this](ui::Scene* panel) { if (panel) ctx.ui.stack.Raise(panel); };
        tips.unbind=[this](const char* key) { ctx.ui.actions.Unbind(key); };
        tips.bind=[this](const char* key,DialogAction action) {
            ctx.ui.actions.Bind(key,[this,action](auto&,const MauiEvent& e,const auto&) {
                return dialog.Dispatch(action,e);
            });
        };
        dialog.Initialize();
        video.Start(menu.textures.device,ctx.command,test);
        // The loading scene already owns its background video. The cinematic
        // control has a second decoder and remains alive after loading closes.
        ctx.ui.movie=[this](ui::Element& e) -> ui::SceneMovie* {
            if (e.name!="movie") return nullptr;
            if (!clip) clip=std::make_unique<ui::SceneMovie>(e,&video.player);
            return &clip->node==&e?clip.get():nullptr;
        };
        movie.Initialize();
        Require(movie.Initialized() && clip,"Campaign movie panel");
        SetMovieFinishedSignal(s.sim.mLua,movie.Signal());
        timing.core.Apply(s.sim.mLua);
        s.services.map=s.sim.mMap;
        s.services.resources=s.sim.mResources;
        auto& cameras=CameraList::Get();
        s.frameServices.cameras=&cameras;
        controls->commanderForHome=setup.commander;
        auto& view=controls->v;
        auto start=s.sim.mArmies.at(s.view.army)->GetStartPosition();
        view.Focus(start.x,start.y,55);
        auto frame=[this] { return GameTimeSource::Frame{s.receiver.tick,s.receiver.fraction}; };
        view.controller.InstallClocks(frame);
        // The hidden runner advances dialogue and rendering without waiting
        // for wall time. Its system clock follows the same virtual seconds.
        if (test) view.controller.clocks[0]=std::make_unique<GameTimeSource>(frame);
        RegisterCameraSimQueries(s.sim.mLua,cameras);
        stockcampaign::PlayerHooks hooks;
        hooks.virtualTime=test;
        hooks.beforeInit=[this](lua_State*) { controls->BindCamera(); };
        hooks.afterInit=[&](lua_State* L) {
            stockskirmish::Script(L,R"lua(
                stockLazy=import('/lua/system/lazyvar.lua')
                stockCamera=import('/lua/system/CameraDefaults.lua')
                stockHandler=import('/lua/user/UserCamera.lua')
            )lua");
            layers.Initialize(L);
            cameras.Defaults().Load(L,view.controller,"/lua/system/CameraDefaults.lua",
                                    "CurrentCameraDefaults",&cameras);
        };
        stockcampaign::ConfigurePlayer(*this,s,tasks,hooks);
        stockskirmish::Script(s.L,R"lua(
            local previous=import
            function import(name)
                local n=string.lower(name)
                if n=='/lua/system/lazyvar.lua' then return stockLazy end
                if n=='/lua/system/cameradefaults.lua' then return stockCamera end
                if n=='/lua/user/usercamera.lua' then return stockHandler end
                return previous(name)
            end
            previous('/lua/user/usercamera.lua').ProcessCameraRequests=stockHandler.ProcessCameraRequests
            assert(GetCamera('WorldCamera') and SyncPlayableRect)
        )lua");
        layers.Bind(s.L);
        results.Bind(feedback,video,painter);
        timing.core.Apply(s.L);
        if (!painter.Initialize(s.L)) throw std::runtime_error(painter.Error());
        pip=std::make_unique<ui::TransmissionView>(s.L,painter,&video.player);
        if (!pip->Load(width,height)) throw std::runtime_error(pip->Error());
        pip->Services().acquire=[this](const char*,SoundHandle&) {
            ++transmissions;
            if (test) {
                const auto& p=pip->State();
                std::printf("Campaign PIP %d %s %.2f %s\n",s.sim.mTick,p.Path().c_str(),
                            p.remaining,p.name->style.text.c_str());
            }
            return false; // This local player has no voice output device.
        };
        pip->Register();
        if (menu.campaign=="SC2_CA_TUT_01") stockcampaign::ConfigureTutorial(s.L);
        loading->StartMission();
    }
    void Tick() {
        if (lua_gettop(s.L)) {
            const char* msg=lua_tostring(s.L,-1);
            throw std::runtime_error(msg?msg:"Campaign Lua stack");
        }
        tasks.Tick();
        if (loading && loading->screen.enabled) {
            readyTick=s.sim.mTick;
            std::printf("Campaign ready tick %d\n",readyTick);
            loading->ContinueMission();
            loading.reset();
        }
        movie.Update();
        lua_getglobal(s.L,"playerSync");
        auto flag=[this](const char* key) {
            lua_getfield(s.L,-1,key);
            bool value=lua_toboolean(s.L,-1);
            lua_pop(s.L,1);
            return value;
        };
        nis=flag("nis");
        inactive=flag("inactive") || nis;
        locked=flag("locked");
        lua_pop(s.L,1);
    }
    bool Modal() const { return dialog.IsOpen() || results.summary.active; }
    void Advance(float seconds) {
        dialog.Update(seconds);
        if (!movie.Active()) {
            if (test) video.clock.now+=std::uint64_t(std::lround(seconds*video.clock.Frequency()));
            if (results.summary.active) {
                ctx.ui.ticks.Update(seconds,&ctx.ui.stack);
                if (results.clip) results.clip->Update();
                return;
            }
            layers.frame->OnFrame(seconds);
            pip->Tick(seconds);
            if (test && pip->State().Pending()) {
                auto end=std::chrono::steady_clock::now()+std::chrono::seconds(30);
                while (pip->State().Pending()) {
                    if (std::chrono::steady_clock::now()>=end)
                        throw std::runtime_error("Campaign transmission preload timeout");
                    std::this_thread::yield();
                    pip->Tick(0);
                }
            }
            return;
        }
        if (clip && clip->playing && clip->player) {
            if (test) {
                auto& stream=dynamic_cast<CMovie&>(*clip->player);
                unsigned before=stream.FrameIndex();
                video.clock.now+=std::uint64_t(std::ceil(double(video.clock.Frequency())/stream.GetFrameRate()))+1;
                auto timeout=std::chrono::steady_clock::now()+std::chrono::seconds(30);
                do {
                    clip->Update();
                    if (stream.FrameIndex()!=before) {
                        ++movieFrames;
                        break;
                    }
                    if (!clip->playing) break;
                    if (std::chrono::steady_clock::now()>=timeout)
                        throw std::runtime_error("Campaign movie frame timeout");
                    std::this_thread::yield();
                } while (true);
            } else clip->Update();
        }
        movie.Update();
    }
    bool Input(Window::Input m) {
        if (movie.Active()) {
            if (m.type==WM_KEYDOWN && m.key==VK_ESCAPE) {
                MauiEvent event;
                event.type=MET_Char;
                event.keyCode=27;
                movie.Handle(event);
            }
            return true;
        }
        if (Modal()) {
            auto* panel=dialog.IsOpen()?dialog.Current():results.summary.scene;
            auto* hit=panel?panel->Pick(short(LOWORD(m.point)),short(HIWORD(m.point)),false):nullptr;
            if (m.type==WM_MOUSEMOVE) hover=hit;
            if (m.type==WM_LBUTTONDOWN) pressed=hit;
            if (m.type==WM_LBUTTONUP && hit!=pressed) hit=nullptr;
            if (m.type==WM_LBUTTONUP || m.type==WM_CAPTURECHANGED) pressed=nullptr;
            if (hit && (m.type==WM_LBUTTONDOWN || m.type==WM_LBUTTONUP || m.type==WM_MOUSEMOVE)) {
                MauiEvent event;
                event.x=float(short(LOWORD(m.point)));event.y=float(short(HIWORD(m.point)));
                event.type=m.type==WM_MOUSEMOVE?MET_MouseMotion:
                           m.type==WM_LBUTTONDOWN?MET_ButtonPress:MET_ButtonRelease;
                event.keyCode=m.type==WM_MOUSEMOVE?0:1;
                auto* current=panel;
                ctx.ui.ticks.Dispatch(*hit,event);
                if (current!=(dialog.IsOpen()?dialog.Current():results.summary.active?results.summary.scene:nullptr))
                    hover=pressed=nullptr;
            }
            return true;
        }
        return (locked || inactive) && m.key!=VK_ESCAPE;
    }
    void Draw(PrimBatcher& batch) {
        if (!movie.Active() && !results.summary.active) {
            layers.Draw(batch);
            if (!pip->Draw(batch)) throw std::runtime_error(pip->Error());
        }
        auto* panel=movie.Active()?movie.panel:dialog.IsOpen()?dialog.Current():
                    results.summary.active?results.summary.scene:nullptr;
        if (!panel) return;
        ui::ScenePainter::State state{width,height,hover,pressed,{},{}};
        state.surface=[this,&batch](const ui::Element& e) {
            if (clip && &clip->node==&e && clip->playing) clip->Draw(batch);
            if (results.clip && &results.clip->node==&e && results.clip->playing)
                results.clip->Draw(batch);
            return true;
        };
        for (auto* e:panel->Layers()) if (!painter.Prepare(*e)) throw std::runtime_error(painter.Error());
        if (!painter.Draw(batch,*panel,state)) throw std::runtime_error(painter.Error());
    }
};
} // namespace stockplay
