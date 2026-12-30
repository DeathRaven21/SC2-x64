#pragma once
#include "stock_campaign_user.h"
#include "stock_player_rally.h"
#include "stock_tutorial_view.h"
#include "stock_play_cinematic.h"
#include "stock_play_results.h"
#include "../src/moho/UserSessionLua.h"
#include "../src/moho/CameraStartup.h"
#include "../src/moho/TransmissionView.h"
#include "stock_play_frontend.h"
#include "../src/moho/UIDialogLua.h"

namespace stockplay {
// Install native closures before the sim scripts name their serializable
// globals. Each new or restored VM must resolve the names to this launch's
// live camera and movie services, never to a pointer from a previous game.
struct CampaignServices {
    struct Queries final : CScrLuaInitForm {
        explicit Queries(LuaInitGroup& group)
            :CScrLuaInitForm(group,"CameraQueries","<global>","") {}
        void Apply(lua_State* L) const override { RegisterCameraSimQueries(L,CameraList::Get()); }
    };
    MenuLaunchState& menu;
    WindowMovie player;
    MovieDurationBinding duration;
    Queries queries;

    CampaignServices(MenuLaunchState& state,bool test)
        :menu(state),duration(menu.dialog.groups,&player.system),queries(menu.dialog.groups.sim) {
        player.Start(menu.textures.device,menu.context.command,test);
    }
    ~CampaignServices() { player.system.runtime.Shutdown(); }
};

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
    bool test,restoring;
    bool virtualTime=test;
    CTaskStage tasks;
    UserSessionLuaBindings clocks{s.groups,s.orders};
    Controls* controls=nullptr;
    PlayerWorldMeshes actors{s,s.groups};
    stockcampaign::CampaignUnits units{s};
    DialogHost tips;
    UIDialog dialog{tips};
    UIDialogLua feedback{dialog,{},{},{}};
    WindowMovie& video;
    PlayerLayers layers;
    CampaignResults results{s,ctx};
    ui::Element* hover=nullptr;
    ui::Element* pressed=nullptr;
    int heldButton=0;
    ui::ScenePainter painter{menu.textures.device};
    std::unique_ptr<ui::TransmissionView> pip;
    std::unique_ptr<ui::SceneMovie> clip;
    MoviePlayback& movie;
    stockworld::Session::Mission setup;
    int readyTick=0;
    unsigned transmissions=0,movieFrames=0;
    bool nis=false;
    bool inactive=false,locked=false,firstView=true;

    CampaignPlayer(stockworld::Session& session,CampaignServices& services,
                   std::unique_ptr<MatchLoading>& current,bool restored)
        :s(session),menu(services.menu),bridge(menu.dialog),ctx(menu.context),groups(bridge.groups),
         command(ctx.command),loading(current),test(current->test),restoring(restored),
         video(services.player),movie(bridge.playback) {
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
        // Carry the campaign's own selection handlers and marker group
        // through the same frame submissions as skirmish factories.
        actors.Initialize();
        tips.load=[this](const char* alias,const char* path) { return ctx.ui.stack.Load(alias,path); };
        tips.remove=[this](const char* alias) { ctx.ui.stack.Remove(alias); };
        tips.raise=[this](ui::Scene* panel) { if (panel) ctx.ui.stack.Raise(panel); };
        tips.unbind=[this](const char* key) { ctx.ui.actions.Unbind(key); };
        // UIDialog::SetVisible (0xc87f20) requests a regular world pause.
        // The simulation can still consume orders already in the input queue.
        tips.requestPause=[this](bool pause) {
            if (pause) s.input.RequestPause();
            else s.input.RequestResume();
        };
        tips.bind=[this](const char* key,DialogAction action) {
            ctx.ui.actions.Bind(key,[this,action](auto&,const MauiEvent& e,const auto&) {
                return dialog.Dispatch(action,e);
            });
        };
        dialog.Initialize();
        // The loading scene already owns its background video. The cinematic
        // control has a second decoder and remains alive after loading closes.
        ctx.ui.movie=[this](ui::Element& e) -> ui::SceneMovie* {
            if (e.name!="movie") return nullptr;
            if (!clip) clip=std::make_unique<ui::SceneMovie>(e,&video.player);
            return &clip->node==&e?clip.get():nullptr;
        };
        movie.Initialize();
        Require(movie.Initialized() && clip,"Campaign movie panel");
        // 0xb1e3e0 opens a labeled scene movie with the language settings
        // populated by Localization.lua, including the alternate German VO.
        const auto& language=LanguageSettings::Get();
        clip->subtitle=language.subtitleChannel;
        clip->audio=language.audioTrack;
        SetMovieFinishedSignal(s.sim.mLua,movie.Signal());
        s.services.map=s.sim.mMap;
        s.services.resources=s.sim.mResources;
        auto& cameras=CameraList::Get();
        s.frameServices.cameras=&cameras;
        auto& view=controls->v;
        // Missions and tutorials both open on the full map. Their first
        // camera requests set the limits and move to the scripted shot.
        ConfigureCampaignCamera(view.controller,*s.sim.mMap,{0,0},{float(width),float(height)},
                                cameras.Defaults().settings.extraWidth);
        view.SyncCamera();
        auto frame=[this] { return GameTimeSource::Frame{s.receiver.tick,s.receiver.fraction}; };
        view.controller.InstallClocks(frame);
        // The hidden runner advances dialogue and rendering without waiting
        // for wall time. Its system clock follows the same virtual seconds.
        if (virtualTime) view.controller.clocks[0]=std::make_unique<GameTimeSource>(frame);
        stockcampaign::PlayerHooks hooks;
        hooks.virtualTime=virtualTime;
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
        units.Bind(virtualTime);
        stockskirmish::Script(s.L,R"lua(
            local previous=import
            function import(name)
                local n=string.lower(name)
                if n=='/lua/system/lazyvar.lua' then return stockLazy end
                if n=='/lua/system/cameradefaults.lua' then return stockCamera end
                if n=='/lua/user/usercamera.lua' then return stockHandler end
                return previous(name)
            end
            -- SimCamera can change zoom, pitch and pan settings after the
            -- first native camera bind, including on the first restored tick.
            local updateCamera=stockCamera.UpdateCurrentCameraDefaults
            function stockCamera.UpdateCurrentCameraDefaults(data)
                updateCamera(data)
                playerSync.cameraDefaultsChanged=true
            end
            previous('/lua/user/usercamera.lua').ProcessCameraRequests=stockHandler.ProcessCameraRequests
            assert(GetCamera('WorldCamera') and SyncPlayableRect)
        )lua");
        layers.Bind(s.L);
        results.Bind(feedback,video,painter);
        if (!painter.Initialize(s.L)) throw std::runtime_error(painter.Error());
        pip=std::make_unique<ui::TransmissionView>(s.L,painter,&video.player);
        if (!pip->Load(width,height)) throw std::runtime_error(pip->Error());
        pip->Services().acquire=[this](const char* source,SoundHandle& sound) {
            ++transmissions;
            if (test) {
                const auto& p=pip->State();
                std::printf("Campaign PIP %d %s %.2f %s\n",s.sim.mTick,p.Path().c_str(),
                            p.remaining,p.name->style.text.c_str());
            }
            if (!PlayerAudio::Enabled()) return false;
            SoundManager::Get().GetEvent(source,sound);
            if (test) std::printf("Campaign voice %s ready %d\n",source,int(sound.event!=nullptr));
            return sound.event!=nullptr;
        };
        pip->Register();
        if (menu.campaign=="SC2_CA_TUT_01" || menu.campaign=="SC2_CA_TUT_02")
            stockcampaign::ConfigureTutorialView(s.L,cameras);
        // A fresh mission starts with the command HUD inactive, even for
        // Skip Briefing. ScenarioGameSetup restores it via Sync.DeactivateUI
        // after the opening fade. A restored sim won't send that message.
        if (!restoring) {
            stockskirmish::Script(s.L,"DeactivateUI(true)");
            loading->StartMission();
        }
    }
    void Tick() {
        units.TakeForeignSelectionError();
        if (lua_gettop(s.L)) {
            const char* msg=lua_tostring(s.L,-1);
            throw std::runtime_error(msg?msg:"Campaign Lua stack");
        }
        if (virtualTime) tasks.Tick();
        if (!restoring && loading && loading->screen.enabled) {
            if (!readyTick) {
                readyTick=s.sim.mTick;
                std::printf("Campaign ready tick %d\n",readyTick);
                loading->ShowContinue();
            }
            // The prompt accepts a press as soon as permission arrives.
            // Publish the remaining startup frames while waiting, keeping
            // UIGetTransitionToGame false until the actual press.
            if (loading->ContinueMission(s.sim.mTick>=stockworld::Session::StartupTicks)) {
                std::printf("Campaign continue tick %d\n",s.sim.mTick);
                loading.reset();
            }
        }
        movie.Update();
        ReadFlags();
        if (firstView && !restoring) {
            firstView=false;
            // These frames are published before the window starts drawing.
            // Apply the first Sync defaults before the mission saves its
            // opening pose. A new zoom limit is not a mouse-wheel gesture.
            auto& view=controls->v;
            auto& camera=view.controller;
            camera.distance=std::min(camera.distance,camera.MaxDistance());
            camera.Advance(*s.sim.mMap,1.f,0.f);
            camera.RefreshView();
            view.SyncCamera();
        }
    }
    void ReadFlags() {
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
        const bool restoreCamera=flag("cameraDefaultsChanged");
        if (restoreCamera) {
            lua_pushnil(s.L);
            lua_setfield(s.L,-2,"cameraDefaultsChanged");
        }
        lua_pop(s.L,1);
        if (restoreCamera) {
            auto& cameras=CameraList::Get();
            Require(cameras.Defaults().Load(s.L,controls->v.controller,"/lua/system/CameraDefaults.lua",
                                            "CurrentCameraDefaults",&cameras),"Updated camera defaults");
        }
        UpdateCapture();
    }
    bool Modal() const { return dialog.IsOpen() || results.summary.active; }
    void UpdateCapture() {
        if (controls) controls->SuspendWorld(movie.Active() || Modal() || locked || inactive);
    }
    void DisplayFrame() {
        // Run once after all SimFrames are delivered, including updates
        // with no beat. A WaitSeconds started in OnSync begins this frame.
        // Scripted checks use one virtual display frame per beat instead.
        if (virtualTime) return;
        tasks.Tick();
        ReadFlags();
    }
    void Advance(float seconds) {
        UpdateCapture();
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
    bool Input(Window::Input m,bool playerPanel=false) {
        // Pass cancellation on to the player HUD even while the mission is
        // modal so held build keys and captured controls can release.
        if (m.type==WM_CANCELMODE || m.type==WM_CAPTURECHANGED ||
            m.type==WM_KILLFOCUS || m.type==WM_MOUSELEAVE) {
            if (m.type!=WM_CAPTURECHANGED && hover) {
                MauiEvent leave;
                leave.type=MET_MouseExit;
                ctx.ui.ticks.Dispatch(*hover,leave);
                hover=nullptr;
            }
            if (pressed) pressed->buttonPressed=false;
            pressed=nullptr;
            heldButton=0;
            return false;
        }
        UpdateCapture();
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
            if (controls) controls->PanelPointer(m);
            auto current=[this]() -> ui::Scene* {
                return dialog.IsOpen()?dialog.Current():results.summary.active?results.summary.scene:nullptr;
            };
            auto* panel=current();
            const bool wasDialog=dialog.IsOpen();
            int down=m.type==WM_LBUTTONDOWN?1:m.type==WM_RBUTTONDOWN?2:m.type==WM_MBUTTONDOWN?3:0;
            int up=m.type==WM_LBUTTONUP?1:m.type==WM_RBUTTONUP?2:m.type==WM_MBUTTONUP?3:0;
            if (!panel || (!down && !up && m.type!=WM_MOUSEMOVE)) return true;
            auto* hit=panel->Pick(short(LOWORD(m.point)),short(HIWORD(m.point)),false);
            MauiEvent event;
            event.x=float(short(LOWORD(m.point)));
            event.y=float(short(HIWORD(m.point)));
            auto send=[&](ui::Element* item,EMauiEventType type,int button=0) {
                if (!item) return;
                event.type=type;
                event.keyCode=button;
                ctx.ui.ticks.Dispatch(*item,event);
            };
            if (hover!=hit) {
                send(hover,MET_MouseExit);
                hover=hit;
                send(hover,MET_MouseEnter);
            }
            if (down) {
                pressed=hit;
                heldButton=down;
                send(hit,MET_ButtonPress,down);
            } else if (up) {
                if (hit==pressed && up==heldButton) send(hit,MET_ButtonRelease,up);
                else if (pressed) pressed->buttonPressed=false;
                pressed=nullptr;
                heldButton=0;
            } else send(hit,MET_MouseMotion);
            if (current()!=panel) {
                // Both dialog scenes keep their buttons and loaded textures
                // between prompts. End the hover on the old scene before
                // forgetting the target, including tips dismissed on press.
                if (wasDialog && dialog.Initialized() && hover) {
                    hover->buttonPressed=false;
                    send(hover,MET_MouseExit);
                }
                hover=pressed=nullptr;
                heldButton=0;
            }
            return true;
        }
        if (playerPanel || (!locked && !inactive)) return false;
        if (controls) controls->PanelPointer(m);
        return !((m.type==WM_KEYDOWN || m.type==WM_KEYUP) && m.key==VK_ESCAPE);
    }
    bool DrawLayers() const { return !movie.Active() && !results.summary.active; }
    void Draw(PrimBatcher& batch) {
        auto* panel=movie.Active()?movie.panel:dialog.IsOpen()?dialog.Current():
                    results.summary.active?results.summary.scene:nullptr;
        if (!panel) return;
        ui::ScenePainter::State state{int(width),int(height),hover,pressed,{},{}};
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
