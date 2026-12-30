// Developer play window driven by the stock map, scripts, player frames
// and local command stream. Window creation is hidden unless explicitly requested.
#include "stock_production_check.h"
#include "stock_cursor.h"
#include "stock_map_check.h"
#include "stock_dlc_check.h"
#include "stock_play_frontend.h"
#include "stock_play_data.h"
#include "../src/moho/SteamMapPacks.h"
// Set SC2_USE_STEAM_DLC in both Windows targets to revisit the PC
// subscription path. The portable player detects the local archives.
#ifdef SC2_USE_STEAM_DLC
#include "stock_steam_apps.h"
#endif
#include "stock_splash_check.h"
#include "stock_play_campaign.h"
#include "stock_campaign_launch.h"
#include "stock_play_tutorial_check.h"
#include "stock_play_replay.h"
#include "stock_play_clock.h"
#include "stock_skirmish_camera.h"
#include "stock_play_split.h"
#include "stock_play_end.h"
#include "stock_play_record.h"
#include "stock_play_controller.h"
#include "stock_play_controller_fixture.h"
#include "stock_play_keys_check.h"
#include "stock_play_capture.h"
#include "../src/moho/SimulationTime.h"
#include "../src/moho/D3DTextureResource.h"
#include "../src/moho/StrategicSettings.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/GameTime.h"
#include "../src/moho/UserPanel.h"
#include "../src/moho/MauiBitmap.h"
#include "../src/moho/Scoreboard.h"
#include "../src/moho/UserMeshSight.h"
#include "../src/moho/UserSound.h"
#include "../src/moho/UIAction.h"
#include "../src/moho/PrimBatcher.h"
#include "../src/moho/VisionPass.h"
#include "../src/moho/UnitOverlay.h"
#include "../src/moho/CommandOverlay.h"
#include "../src/moho/UIConsole.h"
#include "../src/moho/LuaTable.h"
#include "../src/moho/UICommandGraph.h"
#include "../src/moho/PlacementOverlay.h"
#include "../src/moho/GroundDecals.h"
#include "../src/moho/GroundDecalAtlas.h"
#include "../src/moho/SceneEffects.h"
#include "../src/moho/SceneRender.h"
#include "../src/moho/SceneShadows.h"
#include "../src/moho/SceneWater.h"
#include "../src/moho/SceneLights.h"
#include "../src/moho/SkyDome.h"
#include "gpg/PipelineState.h"
#include "../src/moho/DoScript.h"
#include "../src/moho/GameColors.h"
#include <chrono>
#include <set>
#include "stock_team_save.h"
#include "../src/moho/AbilityBlueprint.h"

namespace stockplay {
Window* window=nullptr;
CD3DDeviceResources* device=nullptr;
Launch launch;
bool exercise=false,ai=false,escapeMovie=false,checkCombat=false,checkWave=false,checkTutorial=false;
bool completeTutorial=false;
const char* output=nullptr;
SessionChange nextSession;
bool checkGantry=false,checkDisplay=false,checkCombatAudio=false;
bool checkFiles=false,checkTeam=false,checkCampaignFiles=false,checkController=false,checkStartup=false;
bool checkCampaignImport=false,checkOpening=false;
std::string expectedCampaign="SC2_CA_U01";
PackCheck checkPack;
bool checkDLCUnlock=false;
std::array<std::string,2> campaignFiles;
TeamSaveCheck team;
unsigned checkPhase=0;
int checkOutcome=0;
bool checkCampaignDefeat=false;
bool checkClock=false;

// The view's batched icons belong to its atlas. Restore the rule data's
// original textures before destroying the overlay or unloading the session.
struct IconBindings {
    using Icons=decltype(REntityBlueprint::mStrategicIcons);
    std::map<REntityBlueprint*,Icons> original;
    draw::UnitOverlay& hud;
    explicit IconBindings(draw::UnitOverlay& h):hud(h) {
        ScriptState ui;
        GameColors colors;
        Require(DoScript(ui.Get(),"/lua/ui/game/strategicIcons.lua"),"Icon module");
        Require(!ui.Run("function import(path) assert(path=='/lua/ui/game/strategicIcons.lua'); "
                        "return _G end","@module"),"Icon import");
        auto& state=hud.LoadIcons(colors.Environment(),ui.Get());
        for (auto& image:state.icons.generic) Require(bool(image),"Generic icon");
        Require(state.colors.self && state.colors.unidentified,"Player colors");
    }
    void Prepare(const UserFrameReceiver& frame) {
        for (auto& [id,record]:frame.Entries()) {
            auto* bp=record.object->mBlueprint;
            if (!bp || bp->mStrategicIconName.mName.empty()) continue;
            if (original.try_emplace(bp,bp->mStrategicIcons).second)
                bp->REntityBlueprint::PostLoad(hud.ResourceHost(),hud.Textures());
        }
    }
    ~IconBindings() {
        for (auto& [bp,icons]:original) bp->mStrategicIcons=std::move(icons);
    }
};

struct Player final : draw::SceneGeometry {
    Window& host;
    stockworld::Session& s;
    CampaignPlayer* mission=nullptr;
    draw::VisionPass fog;
    draw::SkyDome sky;
    draw::CommandMarkers markers;
    draw::ScenePostProcess post;
    stockframe::View v;
    D3DCommandScope graphics{v.library,v.device};
    std::shared_ptr<gpg::gal::Texture> screenshot;
    UIConsole::Session consoleSession{UIConsole::Get(),s.sim,s.view,
        [this](const UserEntity& entity) { return v.scene.LookupMesh(entity); }};
    Controls controls;
    SplitView split{controls};
    draw::UnitOverlay hud;
    CommandFeedback feedback{ResourceManager::Get()};
    CommandFeedbackLuaBindings feedbackBindings{s.groups,feedback};
    AudioScripts sounds{s.groups};
    std::optional<UserSessionLuaBindings> soundClock;
    IconBindings icons{hud};
    std::shared_ptr<UserPanel> user;
    MauiCursorUI pointer{v.device,hud};
    PlayerUI panels{controls};
    std::unique_ptr<ControllerFixture> padFixture;
    PlayerController<Controls> controller{controls};
    std::unique_ptr<ReplayPlayer> replay;
    std::unique_ptr<PlayerResults> results;
    draw::PlacementOverlay placement{host.renderer,v.library,v.device,hud};
    draw::CommandOverlay orders{s.input,host.renderer,v.library,v.device,hud};
    draw::GroundDecals decals{host.renderer,v.library,v.device,*v.world.terrain};
    draw::GroundDecalAtlas atlas;
    draw::SceneEffects effects{host.renderer,v.library,v.device};
    draw::SceneShadows shadows{host.renderer,v.library,v.device,*v.world.map};
    draw::SceneWater water{host.renderer,v.library,v.device,*v.world.map};
    draw::SceneLights lights;
    SharedRandom visual{1550000000,777};
    LocalClock localClock;
    float fraction=1,elapsed=0;
    unsigned draws=0,worldIcons=0,worldResources=0;
    ProductionCheck<Player> construction{*this};
    ViewResources viewResources{hud,v.device};

    void NotifyResize() {
        if (s.frameServices.ui) s.frameServices.ui->OnApplicationResize(0,width,height);
        else UIState(UIConsole::Get(),Console::Get(),s.L).OnApplicationResize(0,width,height);
    }

    Player(Window& w,stockworld::Session& session,stocksave::Session* slot,CampaignPlayer* campaign=nullptr,
           stockreplay::Playback* playback=nullptr,MenuLaunchState* retained=nullptr,
           MatchRecording* recording=nullptr)
        :host(w),s(session),mission(campaign),v(s,host.renderer,*device,[this](const gpg::Bdf& file) {
             Require(fog.ReadInfo(file),"Visibility settings");
             Require(sky.ReadInfo(file),"Map sky");
         },launch.match.id,&post),controls{host,s,v},hud(v.library) {
        // Match WRenViewport::OnDeviceLost without destroying the camera,
        // map, unit models, pending orders or the session's Lua state.
        viewResources.releaseScene=[this] {
            draw::MeshRenderer::Get().Reset(false);
            sky.Release();
            decals.ReleaseTargets();
            panels.ranges.renderer.Reset();
            panels.ranges.masks.ReleaseVisibility();
            fog.Reset();
            shadows.ReleaseTargets();
            activeShadowQuality=-1;
            water.ReleaseTargets();
            effects.ReleaseTargets();
            split.Release();
            post.Reset();
            v.target={};
        };
        viewResources.restoreScene=[this,retained] {
            Require(v.target.Resize(host.renderer,width,height,true),"Restore scene targets");
            Require(effects.RestoreStreams(),"Restore live particles and trails");
            const bool resized=v.frame.width!=width || v.frame.height!=height;
            if (resized) {
                v.frame.width=width;
                v.frame.height=height;
                v.controller.SetViewport({0,0},{float(width),float(height)});
                v.controller.RefreshView();
                split.Resize();
                v.SyncCamera();
                if (retained) retained->context.ui.Resize(width,height);
                panels.Resize(width,height);
                if (mission && mission->pip) mission->pip->Resize(width,height);
                if (replay) replay->watch.hud.Resize(width,height);
            }
            // The PC notifies the live UI after the viewport is restored,
            // even when its dimensions are unchanged (0xa4cba0, 0xa3c0c0).
            // Hidden tests have no desktop viewport. Exercise the Lua resize
            // separately so a monitor hotplug cannot interrupt a scripted order.
            if (!exercise || resized) NotifyResize();
        };
        v.frame.width=width;
        v.frame.height=height;
        sky.SetBounds(*v.world.map);
        Require(placement.LoadLighting(v.directory),"Building preview lighting");
        Require(orders.LoadLighting(v.directory),"Queued building lighting");
        BasicBDFLoadInterface io;
        Require(atlas.Load(io,Resolve(v.base+".decals.bdf").c_str()),"Map decal atlas");
        // Map decal additions arrive on the first player frame, before
        // the stock input fixture finishes binding the commander at tick 10.
        feedback.rules=s.sim.mRules;
        feedback.textures=&hud.Textures();
        s.frameServices.terrain=v.world.environment.get();
        s.frameServices.lights=&lights;
        s.frameServices.decals=&decals;
        if (mission) {
            mission->controls=&controls;
            panels.campaignDialog=&mission->dialog;
            if (checkCampaignImport && checkPhase) mission->virtualTime=false;
        }
        else soundClock.emplace(s.groups,s.orders);
        if (playback) replay=std::make_unique<ReplayPlayer>(s,*playback,panels);
        if (retained && slot && !mission && (slot->Loaded()?bool(slot->SkirmishManager()):
                                            retained->pending && retained->pending->mManager))
            results=std::make_unique<PlayerResults>(panels,*retained,*slot,recording);
        if (checkOutcome) {
            Require(exercise && !IsWindowVisible(host.window) && !mission && results &&
                    !s.sim.mTick,"Hidden skirmish outcome setup");
            // A kill after publishing frame ten runs one tick later than
            // the original in-simulation observer. Schedule the same task.
            lua_pushboolean(s.sim.mLua,checkOutcome>0);
            lua_setglobal(s.sim.mLua,"outcomeWin");
            stockskirmish::Script(s.sim.mLua,R"lua(
                outcomeChanges={}
                ForkThread(function()
                    local army=outcomeWin and 2 or 1
                    local unit
                    local armed=false
                    while GetGameTick()<180 do
                        local t=GetGameTick()
                        if t>=8 then
                            unit=unit or assert(ArmyBrains[army]:GetListOfUnits(categories.COMMAND,false)[1])
                            if t==10 and outcomeWin then unit:Kill() end
                            local changed=unit.SelfDestructThread and true or false
                            if changed~=armed then
                                table.insert(outcomeChanges,t)
                                armed=changed
                            end
                            if unit.Dead or unit:IsDead() or ArmyBrains[army]:IsDefeated() then
                                outcomeDead=t
                                return
                            end
                        end
                        WaitTicks(1)
                    end
                end)
            )lua");
        }
        // Live games play the PC entrance. The position-sensitive input
        // fixtures specify their own initial camera at tick ten.
        const bool entrance=!mission && !replay && (!exercise || checkOpening ||
                            (checkStartup && slot && (slot->Loaded() || checkPhase)));
        // CameraList::Create resets the view with the current process
        // defaults before loading this session's camera script.
        const auto openingCamera=CameraList::Get().Defaults().settings;
        // PopFrame releases the beat to the issue worker before ApplyAt.
        // OnSync can submit a pause here and must see the full input lead.
        if (mission) mission->setup.beforeSync=[this] { localClock.Refill(s); };
        s.Prepare("",[this](const SimFrame& f) {
            if (replay) replay->watch.Observe(f);
            if (!mission && exercise) sounds.Tick();
            if (checkWave && mission && mission->menu.campaign=="SC2_CA_U02") ObserveOffBaseArrival();
            feedback.tick=f.mTick;
            // The initial frames precede WorldCamera registration in BindKeys.
            if (!s.frameServices.cameras) v.controller.shake.Apply(f);
            Require(effects.Apply(f),"Particle updates");
            Require(decals.Good(),"Map decal geometry");
        },mission?&mission->setup:nullptr,[this](lua_State* L) {
            panels.production.layers.InitializeSkirmish(L);
            if (results || replay) ResultNotice::Prepare(L);
            sounds.Install(L,false,exercise);
        },entrance && (!exercise || checkOpening));
        // Campaign load can emit a notification before any world assets
        // are available. Publish it before waiting for the first draw.
        if (mission && mission->restoring && !exercise) PlayerAudio::Pump("loading",0);
        v.cameraDefaultsLoaded=controls.BindKeys();
        if (!exercise) controls.BindPointer();
        // Unlike a Maui view, this camera is constructed directly. Timed
        // zooms in live skirmishes use the system clock, even across a
        // long frame. Missions install both clocks before their first sync.
        // Scripted checks advance a virtual clock through Update instead.
        if (!mission && !exercise)
            v.controller.InstallClocks([this] { return GameTimeSource::Frame{s.receiver.tick,s.receiver.fraction}; });
        s.frameServices.cameras=&CameraList::Get();
        if (!exercise) panels.hud.UseSystemClockForResources();
        user=mission ? mission->units.panel : std::make_shared<UserPanel>(s.L,s.orders);
        // UserPanel installs its session wall clock. Keep the hidden movie
        // and dialogue checks on a single reproducible simulation clock.
        if (mission?mission->virtualTime:exercise)
            stockskirmish::Script(s.L,"function CurrentTime() return GetGameTimeSeconds() end");
        if (!pointer.Attach(s.widget,s.input,s.world,s.services,s.cursorState,stockcursor::setup,&s.orders))
            throw std::runtime_error(pointer.Error());
        user->AttachUnits();
        if (mission) {
            // OnPostLoad restores the playable bounds and map defaults,
            // without replaying the campaign entrance or the avatar zoom.
            // Frame those bounds only after the first sync has applied them.
            if (mission->restoring) {
                auto& camera=v.controller;
                const auto sessionCamera=camera.settings;
                camera.settings=openingCamera;
                FocusWorldCamera(camera,*s.sim.mMap,{0,0},{1,1},nullptr,0);
                camera.settings=sessionCamera;
                camera.SetViewport({0,0},{float(width),float(height)});
                camera.Advance(*s.sim.mMap,1.f,0.f);
                camera.RefreshView();
            }
            v.SyncCamera();
        } else {
            if (replay || entrance) {
                const draw::Point2 size{float(width),float(height)};
                // A spectator keeps the map overview. Only a live player
                // runs the script that zooms into their commander.
                // Use the same collision geometry as subsequent camera frames.
                // The render mesh alone omits the map's collision surfaces.
                if (replay) SkirmishCamera::Overview(v.controller,*s.sim.mMap,size);
                else SkirmishCamera::Open(s.L,v.controller,*s.sim.mMap,size,slot && slot->Loaded());
                v.SyncCamera();
            } else v.Focus(s.initialFocus.x,s.initialFocus.z,55);
            if (exercise) {
                auto& cam=v.controller;
                std::printf("HUD map camera %s %.9g %.9g %.9g %.9g\n",launch.match.id.c_str(),
                            cam.settings.extraWidth,cam.settings.minPitch,float(width)/float(height),cam.MaxDistance());
            }
        }
        s.receiver.localArmy=s.view.army;
        panels.Bind(slot,mission?mission->layers.frame.get():nullptr,retained?&retained->options:nullptr,
                    retained?&retained->context.ui:nullptr,retained?&retained->settings.hud.tipsEnabled:nullptr);
        panels.files.panel.SetStatusFrame([this](bool saving) {
            // File operations run synchronously on this thread. Present once
            // while the game is paused, without polling or stepping the world.
            if (!exercise) { Render();return; }
            auto tick=s.sim.mTick;
            auto& status=panels.files.panel;
            auto* text=status.Find("t_dialog");
            Require(controls.paused && status.DialogOpen() && text && text->visible &&
                    !text->style.text.empty() && text->style.text.find("<LOC ")==std::string::npos,
                    "Pause file progress dialog");
            CapturePanel(saving?".saving.png":".opening_save.png");
            Require(s.sim.mTick==tick,"File dialog advanced the game");
        });
        if (retained) {
            // BindKeys has loaded the shipped defaults and registered this
            // camera. Reapply the same menu profile to the new player VM.
            panels.files.dlc=retained->SkirmishDLC();
            panels.files.packs=retained->packs;
            retained->settings.Bind(s.L,retained->dialog.playback);
            if (!retained->settings.Apply(s.L) && exercise)
                throw std::runtime_error("Match settings");
        }
        if (mission || replay || (slot && !slot->Loaded() && !slot->SkirmishManager()))
            Require(panels.scores.BindInactive(s.L,s.launch.manager),"Guarded PC scoreboard key");
        if (replay) {
            replay->Bind();
            ResultNotice::BindReplay(s,retained->context);
        }
        if (mission) {
            auto next=controls.intercept;
            controls.intercept=[this,next](Window::Input event) {
                // Tutorial hints capture the pointer. The original still
                // handles bound HUD keys behind the hint, keeping simulation
                // orders and camera input blocked until it is dismissed.
                if (mission->dialog.TutorialOpen()) {
                    auto& keys=panels.modalKeys;
                    keys.Track(event.type,event.key);
                    if (event.type==WM_KEYDOWN && !s.sim.mStopped &&
                        (keys.Handle(event.key,event.point,"UI_Lua UIToggleMainMenu()") ||
                         keys.Handle(event.key,event.point,"UI_Lua UIShowKeyBindings()") ||
                         keys.Handle(event.key,event.point,"ToggleResearchMenu"))) return true;
                }
                return mission->Input(event,panels.Modal()) || (next && next(event));
            };
        }
        if (!replay) {
            if (checkController) padFixture=std::make_unique<ControllerFixture>();
            controls.paint.Bind(s.input,s.L,padFixture?&padFixture->clock:nullptr);
            panels.ranges.brush=&controls.paint.Brush();
            controller.Bind(panels.hud,!exercise,padFixture.get());
            controller.localize=panels.hud.PauseHost().localize;
            controller.dialog=[this](const DialogRequest& r) { panels.hud.PauseDialog().Show(r); };
            controller.blocked=[this] { return InputLocked() || panels.worldButtons || panels.panelButtons; };
            controller.modeChanged=[this](bool active) {
                if (active) s.input.mouse.inside=false;
            };
            auto next=std::move(controls.intercept);
            controls.intercept=[this,next](Window::Input event) {
                controller.Observe(event);
                return next && next(event);
            };
        }
        split.Bind([this] { return InputLocked() || panels.Modal() || ShowingResults(); });
        if (results) results->Bind();
        if (slot) slot->Restore(s);
        // ObjectivePanel initializes its scene hidden. A restored campaign
        // can already have active slots and accept a click before Update.
        // Publish visibility without charging time to the first notice.
        panels.UpdateObjectives(0.f,mission && mission->nis);
    }

    void PrepareInitialView(MatchLoading* loading) {
        // The first visible models need complete materials, even when
        // background reads fall behind. Use the same resource records
        // and fallback textures as normal draws. Never wait on a timer.
        for (;;) {
            v.Prepare(1.f,false);
            if (v.scene.Ready()) return;
            auto pending=v.scene.PendingTextures();
            for (auto& texture:pending) {
                if (texture->IsReady()) continue;
                auto* deferred=dynamic_cast<RD3DDeferredTextureResource*>(texture.get());
                Require(deferred,"Initial unit texture");
                deferred->FinishLoad();
                if (loading) loading->Wait(0);
                else {
                    host.Poll();
                    if (host.quit) throw MatchLoading::Closed{};
                }
                if (!v.scene.Good()) break; // device reset while loading
            }
            if (v.scene.Good()) {
                Require(v.scene.Ready(),"Initial unit materials");
                return;
            }
        }
    }

    ~Player() {
        host.ResetPointer();
        if (results) results->view.Shutdown();
        PlayerAudio::EndSession();
        s.client.onFrame={};
        s.frameServices.cameras=nullptr;
        s.frameServices.lights=nullptr;
        s.frameServices.terrain=nullptr;
        s.frameServices.decals=nullptr;
    }

    bool ProjectDecals(const draw::Camera& camera,unsigned head,draw::TerrainTargets& targets) override {
        return decals.ProjectDecals(camera,head,targets,atlas);
    }
    void Depth(const draw::Camera& camera,gal::RenderTarget* fog,bool water,unsigned mask) override {
        v.scene.Depth(camera,fog,water,mask);
    }
    void Opaque(const draw::Camera& camera,const draw::TerrainTargets& targets) override {
        Require(sky.Draw(host.renderer,v.library,v.device,camera),"Draw sky");
        lights.Bind(v.library);
        v.scene.Opaque(camera,targets);
        Require(effects.Draw(camera,true,fraction),"Underwater effects");
    }
    void Blended(const draw::Camera& camera,const draw::TerrainTargets& targets) override {
        // 0xa03260, 0xa03275. Ground indicators are drawn after water and
        // before the second group of models and the above-water effects.
        if (draw::SceneRenderSettings::ui) { // 0xa03248
            Require(hud.DrawSelection(camera,s.receiver,s.orders,fraction,elapsed),"Selection markers");
            feedback.Draw(hud.Primitives(),camera.matrices.view,camera.matrices.projection);
        }
        lights.Bind(v.library);
        v.scene.Blended(camera,targets);
        Require(placement.Draw(camera,targets),"Building preview");
        Require(orders.DrawModels(targets),"Queued building models");
        Require(effects.Draw(camera,false,fraction),"View effects");
    }
    void DrawWorldIndicators(const draw::Camera& camera) {
        Require(hud.DrawResources(camera,*s.sim.mResources,*s.sim.mMap,elapsed),"Resource markers");
        // Both visibility passes use +0x4c4. A player following a teammate
        // after defeat can keep local vision even after losing direct focus.
        auto viewer=s.receiver.localArmy;
        const auto& view=split.Display();
        Require(hud.DrawIcons(s.receiver,s.orders,{camera,view.Focus(),viewer,
                    fraction,false,view.Distance(),view.MaxDistance(),{}}),"Strategic icons");
        bool attached=GetUserOption(s.L,"show_attached_unit_lifebars");
        Require(hud.DrawBars(s.receiver,s.orders,{camera,view.Focus(),viewer,fraction,attached,false}),
                "Health bars");
        Require(hud.DrawProjectiles(s.receiver,s.orders,camera,view.Distance(),fraction,elapsed),
                "Projectile icons");
        Require(hud.DrawProjectileArcs(s.receiver,camera,fraction),"Projectile arcs");
        Require(orders.Draw(camera),"Queued orders");
        Require(placement.DrawBox(s.input,camera),"Selection box");
        worldIcons=hud.IconCount();
        worldResources=hud.ResourceCount();
    }
    bool DrawPanels() const {
        return !mission || (!mission->inactive && !mission->movie.Active()) ||
               panels.hud.MenuVisible() || panels.options.Visible();
    }
    void DrawPointer(const draw::Camera& camera) {
        if (controls.pointer.active) { host.HidePointer();return; }
        auto* current=pointer.Current();
        if (!exercise && s.input.mouse.inside && current && !current->IsJoystickCursor() &&
            current->mVisible && current->mDeviceVisible && current->mDeviceTexture &&
            host.DevicePointer(current->mTexture,current->mHotspot.x,current->mHotspot.y)) return;
        host.HidePointer();
        Require(pointer.Draw(camera,{float(controls.x),float(controls.y)}),"Player cursor draw");
    }
    void Overlays(const draw::Camera& camera) {
        // ren_Ui gates the indicators, MAUI, BDF scenes and cursor. Keep
        // the live controls and their frame callbacks available for input.
        if (!draw::SceneRenderSettings::ui) {
            host.HidePointer();
            worldIcons=worldResources=0;
            if (!ShowingResults()) {
                if (DrawPanels()) panels.UpdateHud(fraction,elapsed);
                if (results) panels.production.layers.frame->OnFrame(elapsed);
            }
            return;
        }
        auto& r=host.renderer;
        gal::OutputContext previous;
        gal::Viewport viewport{};
        r.GetOutput(previous);
        r.GetViewport(viewport);
        r.SetOutput({v.target.Color(),v.target.DepthStencil(),~0u,~0u});
        r.SetViewport({0,0,width,height,0,1});
        r.BeginScene();
        if (ShowingResults()) {
            results->Draw(hud.Primitives(),elapsed);
            DrawPointer(camera);
        } else DrawHud(camera);
        r.EndScene();
        r.GetPipelineState()->ClearTextures();
        r.SetOutput(previous);
        r.SetViewport(viewport);
    }
    bool ShowingResults() const { return results && results->Visible(); }
    void DrawHud(const draw::Camera& camera) {
        if (!draw::SceneRenderSettings::oblivion &&
            (!mission || (!mission->nis && !mission->movie.Active()))) {
            DrawWorldIndicators(camera);
        }
        const bool campaignLayers=mission && mission->DrawLayers();
        panels.Draw(hud,fog,fraction,elapsed,controller.Focused(),DrawPanels(),
                    campaignLayers,campaignLayers?mission->pip.get():nullptr);
        if (replay) replay->Draw(hud.Primitives());
        else controller.Draw(hud.Primitives());
        if (mission) mission->Draw(hud.Primitives());
        if (results) results->Draw(hud.Primitives(),elapsed);
        if (!controller.Focused() && (!mission || (!mission->movie.Active() && !mission->nis)))
            DrawPointer(camera);
        else host.HidePointer();
    }
    void Beat() {
        if (s.sim.mStopped || (ShowingResults() && !results->Finishing())) return;
        // The input snapshot carries the requested focus alongside the
        // camera and selection. GameResult can switch to observer here.
        split.CaptureCameras();
        InputSnapshot input;
        input.Capture(s.driver);
        // SetCameras can wake the driver. This snapshot consumes that
        // request too. Clear it before Advance so a callback from the new
        // frame gets its own timestamp, including when draining a pause.
        s.driver.mPendingSince=0;
        if (mission && !mission->virtualTime) s.syncFraction=localClock.PendingFraction();
        s.client.Advance(&input);
        localClock.Refill(s);
        if (results) results->Beat();
        else if (!mission && !replay) s.DeliverStoppedFrame();
        if (exercise) PlayerAudio::Pump(mission?"campaign":"match",.1f);
        if ((checkWave || checkCampaignFiles) && lua_gettop(s.sim.mLua)) {
            std::printf("Sim stack tick %d depth %d\n",s.sim.mTick,lua_gettop(s.sim.mLua));
            throw std::runtime_error("Unbalanced campaign script stack");
        }
        v.SyncArea();
        user->AttachUnits();
    }
    bool InputLocked() const {
        // A warning keeps receiving controller input until its answer.
        return ShowingResults() || (panels.Modal() && !panels.Warning()) ||
            (mission && (mission->Modal() || mission->inactive || mission->locked || mission->movie.Active()));
    }
    bool WaitingForRestoredWorld() const {
        // A restored objective can already be clicked while the last
        // loading frame is on screen. Enemy markers reach the local
        // viewer on the next recon update. Let the normal clock supply
        // that beat without running a paused or blocked session ahead.
        return mission && mission->restoring && s.sim.mTick==mission->readyTick &&
               !s.sim.mStopped && s.sim.mPausedBy==-1 && !controls.paused &&
               !InputLocked() && !panels.Warning() && !mission->results.paused;
    }
    void Update(double dt) {
        if (mission) mission->Advance(float(dt));
        if (replay) {
            auto tick=s.sim.mTick;
            replay->watch.Update(controls.paused?0:dt);
            fraction=replay->watch.Fraction();
            if (tick!=s.sim.mTick) {
                v.SyncArea();
                user->AttachUnits();
            }
        } else if ((!ShowingResults() || results->Finishing()) && !panels.Warning() && !s.sim.mStopped &&
                   !(mission && (mission->movie.Active() || mission->results.paused))) {
            localClock.Update(s,controls.paused && !ShowingResults(),dt,fraction,[this] { Beat(); });
        }
        if (s.sim.mStopped) fraction=1;
        if (mission) {
            s.receiver.fraction=fraction;
            mission->DisplayFrame();
        }
        elapsed=float(dt);
        MenuPreferences::Flush(s.profile.data);
        if (ShowingResults()) {
            controls.SuspendWorld(true);
            if (!pointer.Advance(elapsed,false)) throw std::runtime_error(pointer.Error());
            return;
        }
        feedback.Advance(elapsed);
        bool locked=InputLocked();
        if (padFixture) controller.Begin(locked,padFixture->Step());
        else if (!replay) controller.Begin(locked);
        if (!locked && !panels.Warning() && !controller.Focused()) controls.Scroll(elapsed);
        s.receiver.fraction=s.cursorState.fraction=fraction;
        v.controller.Advance(*s.sim.mMap,fraction,elapsed);
        controls.PrepareView();
        v.controller.RefreshView(mission && mission->nis,&visual);
        split.Update(fraction,elapsed,visual,mission && mission->nis);
        v.SyncCamera(controls.MouseCamera());
        panels.Advance(elapsed,mission && mission->nis);
        const bool worldInput=controller.Advance(panels.Over() || (replay && replay->Over()),locked,elapsed);
        controls.paint.Advance(controls.axes,controls.MouseCamera(),
                               worldInput && !s.services.controller && !s.input.mouse.captured,
                               controls.keys[VK_SHIFT],elapsed);
        bool worldCursor=worldInput;
        // BDF controls own their clicks, but the PC WorldView stays under
        // them. Re-evaluate its last map point as the camera or selection
        // changes. This keeps the order cursor animating on the button
        // itself without allowing orders through the HUD.
        if (!worldInput && !s.services.controller && s.input.mouse.inside &&
            !s.input.mouse.captured && !controls.worldSuspended &&
            !(mission && (mission->Modal() || mission->inactive || mission->locked || mission->movie.Active()))) {
            if (s.cursorState.current.valid) {
                const auto point=s.cursorState.current.feedback;
                s.input.UpdateCursor(s.cursorState,{point.x,point.y});
            }
            worldCursor=true;
        }
        if (panels.research->Open() && !s.services.controller) worldCursor=false;
        if (!pointer.Advance(elapsed,worldCursor)) throw std::runtime_error(pointer.Error());
    }
    // The PC updates quality before starting a scene. The menu applies its
    // profile after the initial map load and can change it again while paused.
    int activeShadowQuality=-1;
    void ApplyQuality() {
        using D=CD3DDevice;
        D::graphicsFidelity=std::clamp(D::graphicsFidelity,0,std::max(0,D::graphicsFidelitySupported));
        D::waterFidelity=std::clamp(D::waterFidelity,0,std::max(0,D::waterFidelitySupported));
        auto requested=std::clamp(D::shadowFidelity,0,std::max(0,D::shadowFidelitySupported));
        if (requested!=activeShadowQuality) {
            Require(shadows.Initialize(v.directory,requested),"Shadow settings");
            activeShadowQuality=requested;
        }
        if (water.Quality()!=D::waterFidelity)
            Require(water.Initialize(v.directory,D::waterFidelity),"Water settings");
    }
    void Render(bool check=false,const char* file=nullptr,terrainframe::Snapshot* capture=nullptr) {
        if (!check) return RenderFrame(false,file,capture);
        try { RenderFrame(true,file,capture); }
        catch (const terrainframe::CaptureInterrupted&) {
            // Re-render both targets at the same tick after a display loss.
            RenderFrame(true,file,capture);
        }
    }
    void RenderViews(draw::TerrainTargets& inputs) {
        // SceneHead (0xa01d30) clears the output and skips its 3D views
        // during ren_Oblivion. FinishUI and the HUD still run on that head.
        if (draw::SceneRenderSettings::oblivion) {
            auto& r=host.renderer;
            gal::OutputContext previous;
            gal::Viewport viewport{};
            r.GetOutput(previous);
            r.GetViewport(viewport);
            r.SetOutput({v.target.Color(),v.target.DepthStencil(),~0u,~0u});
            r.SetViewport({0,0,width,height,0,1});
            r.Clear(true,false,false,0xff000000,1,0);
            r.SetOutput(previous);
            r.SetViewport(viewport);
            return;
        }
        Require(fog.Project(host.renderer,v.library,s.receiver,s.camera,fraction,v.frame,inputs),
                "Vision mask");
        Require(shadows.Draw(inputs),"Shadow map");
        Require(water.Draw(v.gpu,*v.world.terrain,*v.world.environment,s.camera,v.frame,sky,
                           inputs,&shadows.Layout()),"Water reflection");
        v.Draw(this,inputs,lights.Lights(),[this](draw::TerrainTargets& t) {
            return panels.ranges.Project(v,t,fraction,split.Display().Distance());
        },true);
        Require(decals.Good(),"Terrain decal projection");
        Require(effects.Refract(s.camera,fraction,v.target.Color(),v.target.DepthStencil()),"Refraction");
    }
    void RenderFrame(bool check,const char* file,terrainframe::Snapshot* capture) {
        if (exercise && host.renderer.Test()!=gal::DeviceStatus::Ready) host.Poll();
        ApplyQuality();
        UserMeshSight sight{s.receiver.Player(),s.receiver.FocusArmy(),s.receiver.localArmy,
                            s.receiver.fogOfWar};
        CUserSoundManagerImpl::Get().Update(sight,fraction);
        if (!mission && !exercise) sounds.Tick();
        if (!exercise || replay)
            PlayerAudio::Pump(mission?"campaign":replay?"replay":"match",elapsed);
        SplitView::Drawing drawing(split);
        icons.Prepare(s.receiver);
        lights.Prepare(s.receiver,s.camera,fraction);
        markers.Prepare(feedback,ResourceManager::Get(),s.camera,s.receiver.tick,fraction);
        if (mission) mission->actors.Prepare(markers,fraction);
        else if (panels.rally) panels.rally->actors.Prepare(markers,fraction);
        v.Prepare(fraction,check,lights.Lights(),&markers,&split.Display());
        Require(shadows.Prepare(s.receiver,ResourceManager::Get(),split.Display(),fraction,
                                *v.world.environment),"Shadow casters");
        Require(water.Prepare(s.receiver,ResourceManager::Get(),s.camera,fraction,
                              *v.world.environment,*v.world.terrain),"Reflection geometry");
        auto cursor=s.cursorState.current;
        const bool blocked=InputLocked() || controller.Focused() || panels.Warning();
        const bool overPanel=panels.Over();
        const bool hover=controls.WorldHover(overPanel || (replay && replay->Over()),blocked);
        // Clicking a build slot shows the preview at the last map point
        // while the button still owns the pointer. Only use the stored
        // sample for drawing. Never send this click through to the world.
        const bool retain=overPanel && !blocked && !s.services.controller && !replay &&
            !controls.worldSuspended && !panels.research->Open() &&
            s.input.mouse.inside && !s.input.mouse.captured;
        if (!controls.HasCursor(hover) && !retain) cursor.valid=false;
        placement.SetShiftDown(controls.keys[VK_SHIFT]);
        Require(placement.Prepare(s.input,s.orders,s.world,s.services,cursor,s.camera),"Preview geometry");
        draw::OrderVisibility visibility;
        visibility.local=true;
        visibility.localPause=controls.paused;
        visibility.allowFocusChange=s.input.selection.allowFocusChange;
        visibility.forceOrders=s.input.stick.rightTrigger;
        visibility.suppressOrders=panels.Modal() || controls.axes.disabled;
        // The focused l_abils image has control type 2 at +0x54 (0xb178c0, 0xc203f0).
        static constexpr int abilityImage=2;
        visibility.controllerMode=controller.Focused()?&abilityImage:nullptr;
        visibility.joystick=s.services.controller;
        Require(orders.Prepare(s.camera,visibility,controls.keys[VK_SHIFT],s.receiver.tick,fraction,
                               cursor.hoveredCommand),"Command graph preparation");
        if (check) {
            auto ready=[&] {
                return orders.Ready() && placement.Ready() && decals.Ready() && effects.Ready() &&
                       shadows.Ready() && water.Ready();
            };
            for (int i=0;i<3000 && !ready();++i) Sleep(2);
            Require(ready(),"Preview, decal, effect, water or shadow textures");
        }
        draw::TerrainTargets inputs;
        RenderViews(inputs);
        split.Compose();
        Overlays(s.camera);
        auto& r=host.renderer;
        auto back=r.GetHeadOutput(0).colors[0];
        Require(bool(back),"Window back buffer");
        r.Stretch(v.target.Color(),back,nullptr,nullptr,false);
        if (check) {
            auto expected=Readback(r,v.target.Color(),nullptr);
            auto shown=Readback(r,back,file);
            Require(shown==expected,"Window and scene differ");
            if (capture) *capture=std::move(shown);
        }
        v.target.DumpFrame(r,screenshot);
        r.Present(0);
        ++draws;
    }
    void Caption() {
        if (!Window::diagnosticTitle) return;
        if (replay) {
            auto& watch=replay->watch;
            char line[180];
            std::snprintf(line,sizeof(line),"Supreme Commander 2  |  Replay  |  %s  |  tick %d  |  speed %+d",
                          watch.Finished()?"Finished":watch.Paused()||controls.paused?"Paused":"Playing",
                          s.sim.mTick,watch.Speed());
            SetWindowTextA(host.window,line);
            return;
        }
        auto mode=GetUserCommandMode(s.L);
        std::string label=mode.name.empty()?"Select":mode.name;
        if (mode.name=="build" && mode.data.Push()) {
            lua_getfield(s.L,-1,"name");
            if (auto* name=lua_tostring(s.L,-1)) label=name;
            lua_pop(s.L,2);
        }
        auto speed=s.client.clients.GameSpeed();
        auto& match=launch.match;
        std::string opponent="Sandbox";
        if (match.sides.size()>2) opponent=std::to_string(match.sides.size())+" armies";
        else if (ai && match.sides.size()>1) opponent=match.sides[1].personality+" AI";
        if (speed) opponent+=(speed>0?"  +":"  ")+std::to_string(speed);
        char line[260];
        std::snprintf(line,sizeof(line),"Supreme Commander 2  |  %s test  |  %s  |  %s  |  tick %d"
                      "  |  %zu selected  |  %s  |  Home  Center    Pause  Pause/Resume    Esc  Cancel / Menu",
                      sizeof(void*)==8?"x64":"x86",opponent.c_str(),s.sim.mStopped?"Finished":controls.paused?"Paused":"Running",
                      s.sim.mTick,s.view.selected.size(),label.c_str());
        SetWindowTextA(host.window,line);
    }
    void Play() {
        using Clock=std::chrono::steady_clock;
        if (!replay) localClock.Start(s);
        Caption();
        if (!exercise) ShowWindow(host.window,SW_SHOW);
        auto start=draws;
        auto last=Clock::now();
        auto title=last;
        while (!host.quit) {
            controls.Poll();
            if (mission) mission->results.Change(panels.files.change);
            if (results) results->view.Change(panels.files.change);
            if (host.quit || panels.files.change) break;
            if (host.minimized) {
                WaitMessage();
                last=Clock::now();
                continue;
            }
            auto now=Clock::now();
            auto delta=std::chrono::duration<double>(now-last).count();
            if (delta<1./60) {
                MsgWaitForMultipleObjects(0,nullptr,FALSE,DWORD((1./60-delta)*1000)+1,QS_ALLINPUT);
                continue;
            }
            last=now;
            Update(std::min(.25,delta));
            if (WaitingForRestoredWorld()) continue;
            Render();
            if (exercise && draws-start>=32) {
                if (ai) {
                    PanelClick("menu");
                    PanelClick("b_quit");
                    PanelClick("b_1_2");
                    Require(host.quit,"End via menu");
                } else host.Post(WM_CLOSE);
            }
            if (now>=title) {
                Caption();
                title=now+std::chrono::milliseconds(150);
            }
        }
    }

    // Exercise the same window message pump, hit tests, player orders,
    // rendering and presentation without ever activating the window.
    void FocusTestCommander() {
        // The PC binds Comma to a timed camera move. Set the fixture's
        // exact starting pose directly, without adding a player shortcut.
        auto* commander=s.receiver.FindUnit({0});
        Require(commander && !IsWindowVisible(host.window),"Hidden commander camera setup");
        auto point=commander->mPosition;
        v.Focus(point.x,point.z,55);
    }
    void Key(int code) {
        host.Post(WM_KEYDOWN,code);
        host.Post(WM_KEYUP,code);
        controls.Poll();
    }
    void ModifiedKey(int modifier,int key) {
        host.Post(WM_KEYDOWN,modifier);
        host.Post(WM_KEYDOWN,key);
        host.Post(WM_KEYUP,key);
        host.Post(WM_KEYUP,modifier);
        controls.Poll();
    }
    void Hover(gpg::Vector3 p,draw::PlacementState expected) {
        auto pt=s.camera.Project(p);
        host.Post(WM_MOUSEMOVE,0,MAKELPARAM(std::lround(pt.x),std::lround(pt.y)));
        controls.Poll();
        if (!pointer.Advance(0)) throw std::runtime_error(pointer.Error());
        Render(true);
        Require(pointer.Current(),"Placement cursor");
        auto& ghosts=placement.Ghosts();
        Require(ghosts.size()==1,"Expected a single building preview");
        const auto& ghost=ghosts.front();
        std::printf("Placement at %.0f %.0f status %d tiles %u draws %u\n",ghost.position.x,
                    ghost.position.z,int(ghost.state),placement.Tiles(),placement.ModelDraws());
        Require(ghost.state==expected && placement.Tiles()>0 && placement.ModelDraws()>0,
                "Building preview geometry");
    }
    void Click(gpg::Vector3 p,bool right=false,bool append=false) {
        auto pixel=s.camera.Project(p);
        int x=int(std::lround(pixel.x)),y=int(std::lround(pixel.y));
        Require(x>=0 && x<int(width) && y>=0 && y<int(height),"Test click outside viewport");
        auto pos=MAKELPARAM(x,y);
        WPARAM mods=append?MK_SHIFT:0;
        if (append) host.Post(WM_KEYDOWN,VK_SHIFT);
        host.Post(WM_MOUSEMOVE,mods,pos);
        host.Post(right?WM_RBUTTONDOWN:WM_LBUTTONDOWN,mods|(right?MK_RBUTTON:MK_LBUTTON),pos);
        host.Post(right?WM_RBUTTONUP:WM_LBUTTONUP,mods,pos);
        host.Post(WM_CAPTURECHANGED);
        if (append) host.Post(WM_KEYUP,VK_SHIFT);
        controls.Poll();
    }
    // Start production exclusively through player messages. Observe the
    // order in both queues and wait for the completed mobile unit.
    void Production() {
        auto& commander=*s.receiver.FindUnit({0});
        auto* factory=s.sim.mRules->FindUnit(RResId("uub0001"));
        auto* tank=s.sim.mRules->FindUnit(RResId("uul0101"));
        Require(factory && tank,"Factory blueprints");
        construction.Select("uub0001");
        Require(GetUserCommandMode(s.L).name=="build","Factory placement mode");
        gpg::Vector3 site{688,s.sim.mMap->SurfaceHeight(688,330),330};
        BuildSite valid{};
        Require(s.world.CanBuild(s.services,*factory,{site.x,site.z},valid),"Factory site");
        Click(site);
        auto* order=commander.mQueue->First();
        Require(order && order->Type()==UNITCOMMAND_BuildMobile &&
                order->mConstant.mBlueprint==factory,"Factory prediction");
        auto find=[&](RUnitBlueprint* blueprint) -> UserUnit* {
            for (auto& [id,e]:s.sim.mEntities->Units()) {
                auto* unit=e->AsUnit();
                if (unit && (id>>20)==0 && unit->GetUnitBlueprint()==blueprint && !unit->IsBeingBuilt())
                    return s.receiver.FindUnit({id});
            }
            return nullptr;
        };
        for (int i=0;i<980 && !find(factory);++i) {
            Update(.1);
            if (i%40==0) Render();
        }
        auto* owner=find(factory);
        Require(owner,"Land factory did not complete");
        auto position=owner->mPosition;
        std::printf("Factory ready tick %d at %.2f %.2f unit %u\n",
                    s.sim.mTick,position.x,position.z,owner->mId.value);
        v.Focus(position.x,position.z,60);
        Render(true);
        Click(position);
        Require(s.driver.mSelection.Contains(owner->mId.value),"Factory selection");
        Render(true);
        Require(panels.rally && panels.rally->actors.meshes.Size()==1 &&
                PlayerWorldMeshes::VisibleUEF(markers),"Visible UEF factory rally");
        construction.Select("uul0101");
        auto* command=owner->mQueue?owner->mQueue->First():nullptr;
        Require(command && command->mPending && command->Type()==UNITCOMMAND_BuildFactory &&
                command->mConstant.mBlueprint==tank,"Tank prediction");
        auto productionId=command->mConstant.mId;
        bool confirmed=false;
        for (int i=0;i<800 && !find(tank);++i) {
            Update(.1);
            if (auto* job=s.db.Find(productionId);job && !job->mPending) confirmed=true;
            if (i%25==0) Render();
        }
        auto* mobile=find(tank);
        Require(mobile && confirmed,"Factory did not produce tank");
        for (int i=0;i<60;++i) Update(.1);
        Render(true,output);
        Require(v.scene.Find(mobile->mId.value) && v.scene.Find(owner->mId.value),"Factory and tank models");
        std::printf("Tank ready tick %d at %.2f %.2f unit %u\n",
                    s.sim.mTick,mobile->mPosition.x,mobile->mPosition.z,mobile->mId.value);
        auto start=mobile->mPosition;
        Click(start);
        Require(s.driver.mSelection.Contains(mobile->mId.value),"Tank selection");
        Require(!panels.rally->actors.meshes.Size() && panels.rally->actors.renderer.Empty(),"Factory rally cleanup");
        std::printf("UEF factory rally shown and released on tank selection at tick %d\n",s.sim.mTick);
        auto destination=start+gpg::Vector3{8,0,-2};
        destination.y=s.sim.mMap->SurfaceHeight(destination.x,destination.z);
        Click(destination,true);
        auto* move=mobile->mQueue->First();
        Require(move && move->mPending && move->Type()==UNITCOMMAND_FormMove,"Tank move prediction");
        auto& camera=v.controller;
        auto base=camera.Focus();
        auto zoom=camera.Distance();
        // V saves the view and resets to the map limits. Return to
        // normal zoom before checking movement, since wide view clamps
        // both horizontal axes to the center of the whole map.
        Key('V');
        Require(camera.TargetDistance()==camera.MaxDistance() &&
                camera.Distance()>zoom && std::fabs(camera.goal.x-512)<.001f &&
                std::fabs(camera.goal.z-512)<.001f,"Wide view camera");
        auto wide=camera.Distance();
        std::printf("HUD overview %.9g %.9g %.9g %.9g\n",camera.goal.x,camera.goal.z,wide,camera.MaxDistance());
        Key('V');
        auto saved=camera.Focus();
        Require(std::hypot(saved.x-base.x,saved.z-base.z)<.001f && std::fabs(camera.Distance()-zoom)<.001f,
                "Return to saved view");
        std::printf("HUD wide view %.2f restored %.2f\n",wide,zoom);
        Key('T');
        auto* indicator=panels.hud.Find("tracking_bg");
        auto* label=panels.hud.Find("label_tracking");
        Require(camera.TrackedEntity()==mobile && indicator && indicator->visible && label && label->visible,
                "Track selected tank with PC indicator");
        float travel=0;
        for (int i=0;i<180;++i) {
            Update(.1);
            auto visual=s.receiver.Interpolate(*mobile,fraction,-1).position;
            Require(camera.TrackedEntity()==mobile &&
                    std::hypot(camera.goal.x-visual.x,camera.goal.z-visual.z)<.001f,
                    "Track the interpolated tank position");
            travel=std::max(travel,std::hypot(camera.goal.x-start.x,camera.goal.z-start.z));
            if (!(i%20)) Render();
        }
        auto current=mobile->mPosition;
        std::printf("Tank moved to %.2f %.2f distance %.2f tick %d\n",current.x,current.z,
                    std::hypot(current.x-start.x,current.z-start.z),s.sim.mTick);
        Require(!mobile->mQueue->First() &&
                std::hypot(current.x-destination.x,current.z-destination.z)<2,"Tank move result");
        auto follow=camera.Focus();
        std::printf("HUD track %.9g %.9g %.9g %.9g %.9g %.9g\n",
                    start.x,start.z,current.x,current.z,follow.x,follow.z);
        std::printf("HUD tank camera tracked %.2f focus %.2f %.2f tick %d\n",
                    travel,follow.x,follow.z,s.sim.mTick);
        Require(travel>5 && std::hypot(follow.x-current.x,follow.z-current.z)<1,"Moving tank camera");
        CapturePanel(".tracked.png");
        Key('T');
        Require(!camera.TrackedEntity() && !indicator->visible && !label->visible,
                "Toggle off tank tracking and indicator");
        std::puts("HUD tracking indicator followed T and cleared");
        // Restore the test viewpoint for the order occlusion check.
        v.Focus(base.x,base.z,zoom);
        CheckOrders(*mobile);
    }
    void CheckCourtyard() {
        // Leave all unit health, weapons, transport loads and objective
        // triggers under the control of the launched mission.
        stockskirmish::Script(s.sim.mLua,R"lua(
            assert(ScenarioInfo.M1_obj10 and ScenarioInfo.M1_obj10.Active)
            assert(table.getn(ScenarioInfo.COURTYARD_ASSAULT_UNITS)==25)
        )lua");
        auto& objectives=s.objectives.items;
        Require(!objectives.empty(),"Missing courtyard objective");
        std::string last;
        int first=0,complete=0;
        auto status=[&] {
            auto& obj=*objectives.front();
            std::string value=obj.progress+" "+obj.complete;
            if (last==value && s.sim.mTick%250) return;
            last=value;
            std::printf("Courtyard tick %d %s objectives %zu entities %zu\n",s.sim.mTick,
                        value.c_str(),objectives.size(),s.orders.entities.size());
            if (!first && obj.progress!="(0/25)") {
                first=s.sim.mTick;
                Render(true);
                PanelClick("b_obj_icon_1");
                CapturePanel(".progress.png");
                auto* progress=panels.Find("label_objective_status");
                Require(progress && progress->style.text==obj.progress,"Live courtyard HUD progress");
                PanelClick("btn_close");
            }
            if (!complete && obj.complete=="complete") {
                complete=s.sim.mTick;
                CapturePanel(".cleared.png");
            }
        };
        status();
        while (!s.sim.mStopped && s.sim.mTick<3200 && mission->Commander()) {
            Update(.1);
            if (s.sim.mTick%50==0) Render();
            Require(!objectives.empty() && !mission->dialog.IsOpen(),"Courtyard controls");
            status();
            if (complete && objectives.size()>1) break;
        }
        std::printf("Courtyard result first %d complete %d at tick %d\n",first,complete,s.sim.mTick);
        Require(first && complete && objectives.size()>1,"First courtyard engagement");
        CapturePanel(".interlude.png");
    }

    void CampaignResultClick(ui::Scene& panel,const char* name) {
        auto* item=panel.Find(name);
        Require(item && item->enabled && item->visible,"Result action available");
        auto pos=MAKELPARAM((item->rect.x0+item->rect.x1)/2,(item->rect.y0+item->rect.y1)/2);
        auto* picked=panel.Pick(short(LOWORD(pos)),short(HIWORD(pos)),false);
        std::printf("Result action %s hit %s\n",name,picked?picked->name.c_str():"?");
        Require(picked==item,"Result hit test");
        host.Post(WM_MOUSEMOVE,0,pos);
        host.Post(WM_LBUTTONDOWN,MK_LBUTTON,pos);
        host.Post(WM_LBUTTONUP,0,pos);
        host.Post(WM_CAPTURECHANGED);
        controls.Poll();
    }

    int CheckLandOrders(const char* label) {
        int assigned=0;
        auto* acu=mission->Commander();
        Require(acu && !s.driver.mSelection.Contains(acu->mId.value),"Commander must stay in cover");
        for (auto& item:s.view.selected) {
            auto* unit=dynamic_cast<UserUnit*>(item.second.Get());
            auto* order=unit && unit->mQueue?unit->mQueue->First():nullptr;
            Require(order && order->mPending &&
                    (order->Type()==UNITCOMMAND_Move || order->Type()==UNITCOMMAND_FormMove),
                    "Land force move order");
            auto p=order->Target(s.orders.entities).Position();
            std::printf("%s unit %u tick %d type %d target %.9g %.9g %.9g\n",
                        label,unit->mId.value,s.sim.mTick,int(order->Type()),p.x,p.y,p.z);
            ++assigned;
        }
        Require(assigned>0,"No surviving land units");
        std::printf("%s orders %d\n",label,assigned);
        return assigned;
    }

    void CheckReinforcements() {
        auto field=[&](const char* key) {
            auto* L=s.sim.mLua;
            lua_getglobal(L,"ScenarioInfo");
            lua_getfield(L,-1,key);
            bool value=lua_toboolean(L,-1);
            lua_pop(L,2);
            return value;
        };
        auto& targets=s.objectives.items;
        std::size_t seen=0;
        bool bought=false,second=false,transition=false,formed=false;
        int secondTick=0;
        std::string invasion;
        for (int i=0;i<10500 && !s.sim.mStopped;++i) {
            Update(.1);
            int now=s.sim.mTick;
            if (seen!=targets.size()) {
                for (auto& t:targets)
                    std::printf("Wave tick %d %s %s %s %s %s\n",now,t->tag.c_str(),t->type.c_str(),
                                t->title.c_str(),t->progress.c_str(),t->complete.c_str());
                seen=targets.size();
            }
            if (now%50==0) Render();
            if (!bought && field("S1_obj10") && !mission->locked && !mission->inactive) {
                std::printf("Research objective assigned tick %d\n",now);
                for (int j=0;j<40;++j) Update(.1);
                Render(true);
                PanelClick("b_research");
                auto& tech=*panels.research;
                auto before=tech.Available();
                std::printf("Campaign research %s %d points %u nodes tick %d\n",
                            tech.Group().c_str(),before,tech.Nodes(),s.sim.mTick);
                panels.UpdateObjectives(0.f,mission->nis);
                CapturePanel(".research.png");
                Require(tech.Open() && tech.Group()=="LAND" && before>=6,"Mission research access");
                // The objective remains clickable outside the research panel.
                // The PC hides it during a cinematic, then restores the hit.
                auto pos=ControlPoint("b_obj_icon_1");
                panels.UpdateObjectives(0.f,true);
                Require(!panels.objectives->At(LOWORD(pos),HIWORD(pos)),"Cinematic objective input");
                panels.UpdateObjectives(0.f,false);
                Require(ControlPoint("b_obj_icon_1")==pos,"Objective input after cinematic");
                PanelClick("ULB_RANGE");
                Require(tech.LastPurchase() && tech.Available()==before-3,"Mission range research");
                PanelClick("ULU_ARTILLERY");
                Require(tech.LastPurchase() && tech.Available()==before-6,"Mission Demolisher research");
                CapturePanel(".demolisher.png");
                PanelClick("button_close");
                for (int j=0;j<35;++j) Update(.1);
                stockskirmish::Script(s.L,
                    "assert(IsCompletedResearch(GetResearchId('ULB_RANGE')) and "
                    "IsCompletedResearch(GetResearchId('ULU_ARTILLERY')) and GetResearchCosts()==0)");
                std::printf("Campaign confirmed range and artillery tick %d\n",s.sim.mTick);
                bought=true;
            }
            if (mission->nis && !transition && bought && !second && mission->pip->Visible() &&
                mission->pip->State().Path().find("U1_NIS_REV_EN_020_SD")!=std::string::npos) {
                transition=true;
                CapturePanel(".reveal.png");
            }
            if (!second && field("M2_obj10")) {
                stockskirmish::Script(s.sim.mLua,R"lua(
                    assert(ScenarioInfo.HiddenObjectiveSuccess and ScenarioInfo.H1_obj10.Complete)
                    assert(ScenarioInfo.M1_obj20.Complete)
                    assert(ScenarioInfo.S1_obj10.Complete)
                    assert(ScenarioInfo.ReinforcementsArrived)
                    assert(ScenarioInfo.M2_obj10.Active)
                )lua");
                std::printf("Second wave Lua depth %d\n",lua_gettop(s.sim.mLua));
                second=true;
                secondTick=now;
                CapturePanel(".second.png");
                std::printf("Second attack tick %d\n",s.sim.mTick);
            }
            if (second && !formed && now>=secondTick+45 &&
                !mission->inactive && !mission->locked && !mission->Modal()) {
                Render(true);
                ModifiedKey(VK_CONTROL,'L');
                Render(true);
                auto* acu=mission->Commander();
                std::printf("Defense group %zu units at tick %d commander %d\n",s.view.selected.size(),now,
                            int(acu && s.driver.mSelection.Contains(acu->mId.value)));
                Require(acu && !s.driver.mSelection.Contains(acu->mId.value) && s.view.selected.size()>=20,
                        "Select the reinforcements with Ctrl-L");
                Key('M');
                auto at=gpg::Vector3{573.f,s.sim.mMap->SurfaceHeight(573.f,478.f),478.f};
                auto pixel=s.camera.Project(at);
                std::printf("Defense move to %.1f %.1f on screen %.1f %.1f\n",at.x,at.z,pixel.x,pixel.y);
                auto focus=v.controller.Focus();
                std::printf("Defense view %.5f %.5f distance %.5f pitch %.6f pixel %ld %ld\n",
                            focus.x,focus.z,v.controller.Distance(),v.controller.Pitch(),
                            std::lround(pixel.x),std::lround(pixel.y));
                Click(at);
                const int assigned=CheckLandOrders("Defense");
                // The U01 camera starts below the strategic zoom threshold.
                // UIIssuedCommand groups the selection even while the marker
                // is hidden. Observe both views before the next sim tick.
                Update(0);
                auto& overlay=panels.strategic;
                auto& groups=overlay.view.Clumps();
                const auto selection=s.orders.Selected();
                auto group=std::find_if(groups.begin(),groups.end(),[&](const auto& item) {
                    return !item.builder && item.ReadyCount()==selection.size() &&
                           item.AllReadySelected(selection);
                });
                const float nearDistance=v.controller.Distance();
                Require(s.sim.mTick==now && group!=groups.end() && !overlay.scene.Shown() &&
                        nearDistance<StrategicSettings::zoomLowerBound,"Defense order grouping");
                CapturePanel(".defense.png");
                const unsigned groupId=group->id;
                auto zoom=[&](float distance) {
                    v.controller.SetTargetDistance(distance);
                    v.controller.FocusPosition(focus,0);
                    Update(0);
                };
                zoom(StrategicSettings::zoomLowerBound+25);
                std::printf("Defense strategic zoom %.1f to %.1f threshold %.1f tick %d\n",
                            nearDistance,v.controller.Distance(),StrategicSettings::zoomLowerBound,s.sim.mTick);
                auto* marker=overlay.view.Find(groupId);
                Require(s.sim.mTick==now && overlay.scene.Shown() && marker &&
                        marker->ReadyCount()==selection.size() && marker->AllReadySelected(selection),
                        "Defense strategic view");
                auto* box=overlay.scene.Widget(*marker);
                auto name="label_"+std::to_string(groupId);
                auto* number=overlay.scene.Foreground()->Find(name.c_str());
                const int markerX=marker->screenX,markerY=marker->screenY;
                Require(box && box->visible && number && number->visible && number->parent==box &&
                        number->style.text==std::to_string(assigned) &&
                        overlay.Hit(markerX,markerY)==box,"Defense group count marker");
                std::printf("Defense strategic marker %s at %d %d\n",number->style.text.c_str(),
                            markerX,markerY);
                CapturePanel(".strategic.png");
                zoom(nearDistance);
                Require(s.sim.mTick==now && !overlay.scene.Shown() &&
                        !overlay.Hit(markerX,markerY) &&
                        s.orders.Selected().size()==selection.size() &&
                        std::abs(v.controller.Distance()-nearDistance)<.1f,
                        "Defense marker returns to close view");
                formed=true;
            }
            // Survivor occupies an extra row when all starting units survive.
            auto experimental=std::find_if(targets.begin(),targets.end(),[](const auto& item) {
                return item->type=="primary" && item->title.find("<LOC SCENARIO_0417>")==0;
            });
            if (second && experimental!=targets.end() && invasion!=(*experimental)->progress) {
                auto& goal=**experimental;
                invasion=goal.progress;
                std::printf("Experimental attack %d %s %s\n",now,invasion.c_str(),goal.complete.c_str());
                if (invasion=="(1/2)") {
                    CapturePanel(".firstmegalith.png");
                    // Advance the survivors toward the gate to intercept
                    // the second experimental before it reaches the ACU.
                    ModifiedKey(VK_CONTROL,'L');
                    Render(true);
                    Key('M');
                    Click({603.f,s.sim.mMap->SurfaceHeight(603.f,471.f),471.f});
                    CheckLandOrders("Intercept");
                }
            }
            if (mission->dialog.IsOpen()) {
                auto* t=mission->dialog.Current()->Find("t_dialog");
                std::printf("Result notice %s\n",t?t->style.text.c_str():"?");
                CapturePanel(".result.png");
                break;
            }
        }
        std::printf("Mission final tick %d stopped %d ended %d victory %d dialog %d\n",s.sim.mTick,
                    int(s.sim.mStopped),field("OpEnded"),field("OpVictorious"),int(mission->dialog.IsOpen()));
        Require(transition && formed && bought && invasion=="(2/2)","Research and second wave");
        Require(field("OpEnded") && mission->dialog.IsOpen(),"Prime Target result");
        Require(mission->dialog.RequestsPause() && controls.paused && s.input.pause.depth==1,
                "Victory dialog owns a world pause");
        CampaignResultClick(*mission->dialog.Current(),"b_1_1");
        auto& summary=mission->results.summary;
        Require(summary.active && summary.scene,"Result screen activated");
        for (int i=0;i<12;++i) Update(1./30);
        if (auto* clip=mission->results.clip.get();clip && clip->player && clip->playing) {
            mission->video.Advance(*clip,24);
            std::printf("Summary movie %s %dx%d visible %d\n",clip->path.c_str(),
                        clip->player->Width(),clip->player->Height(),int(clip->node.visible));
        } else throw std::runtime_error("Summary movie missing");
        CapturePanel(".summary.png");
        for (auto* item:summary.scene->Layers())
            Require(item->style.text.find("<LOC ")==std::string::npos,"Unresolved summary label");
        for (auto name:{"label_title","label_score","label_difficulty","label_time",
                        "obj_1_label","obj_2_label","obj_3_label","obj_4_label","obj_5_label"}) {
            auto* label=summary.scene->Find(name);
            std::printf("Summary %s %s\n",name,label?label->style.text.c_str():"?");
        }
        for (auto* name:{"op_completed","obj_1_check","obj_2_check","obj_3_check","obj_4_check","obj_5_check"}) {
            auto* item=summary.scene->Find(name);
            Require(item && item->visible,"Missing campaign completion indicator");
        }
        std::string next;
        bool advance=summary.NextOperation(next);
        std::printf("Next operation %d %s\n",advance,next.c_str());
        Require(field("OpVictorious") && advance && next=="SC2_CA_U02","Prime Target victory");
        CampaignResultClick(*summary.scene,"btn_nextop");
        Require(mission->results.Change(panels.files.change) &&
                panels.files.change.kind==SessionChange::Kind::Campaign,"Next campaign action");
        v.library.Verify();
    }

    // The skipped opening can board the commander before Prepare returns
    // at tick ten. Observe each published frame, including the initial ten.
    int pickup=-1,unloaded=-1,arrival=-1;
    void ObserveOffBaseArrival() {
        if (arrival>=0) return;
        auto* commander=mission->Commander();
        if (!commander) return;
        auto& unit=stockskirmish::Actor(s.sim,commander->mId.value);
        auto* parent=unit.mParent.Get();
        const auto& p=commander->mPosition;
        auto* carrier=s.receiver.FindUnit(commander->mAttachedTo);
        if (parent && carrier && pickup<0) {
            Require(carrier->mBlueprint && carrier->mBlueprint->mBlueprintId=="uua0901" &&
                    s.sim.mEntities->Find(commander->mAttachedTo)==parent,"Off Base transport attachment");
            pickup=s.sim.mTick;
            std::printf("Off Base pickup tick %d carrier %u commander %u\n",pickup,
                        carrier->mId.value,commander->mId.value);
        } else if (!parent && !carrier && pickup>=0 && unloaded<0) {
            unloaded=s.sim.mTick;
            std::printf("Off Base unload tick %d at %.2f %.2f\n",unloaded,p.x,p.z);
        }
        // INTRONIS_Transport_Group_Formup_01 from the U02 scenario.
        if (unloaded>=0 && std::hypot(p.x-399.5f,p.z-591.5f)<1.f) {
            arrival=s.sim.mTick;
            std::printf("Off Base form up tick %d at %.2f %.2f\n",arrival,p.x,p.z);
        }
    }
    void CheckOffBaseArrival() {
        for (int i=0;i<1000 && !s.sim.mStopped && s.sim.mTick<300;++i) {
            Update(.1);
            if (i%20==0) Render();
            if (mission->readyTick && !s.objectives.items.empty() && !mission->locked &&
                !mission->inactive && s.sim.mTick>40 && arrival>=0) break;
        }
        Require(pickup>0 && unloaded>pickup && arrival>unloaded && mission->Commander() &&
                !mission->locked && !mission->inactive && !s.objectives.items.empty() &&
                !lua_gettop(s.L) && !lua_gettop(s.sim.mLua),"Off Base transport handoff");
        std::printf("Next mission player %s tick %d %s\n",mission->menu.campaign.c_str(),
                    s.sim.mTick,s.objectives.items.front()->title.c_str());
        CapturePanel(".next.png");
    }
    void CheckCampaignDefeat() {
        Require(mission->menu.campaign=="SC2_CA_U01" && s.sim.mTick<80,
                "Prime Target before commander loss");
        if (checkPhase==1) {
            stockskirmish::Script(s.sim.mLua,R"lua(
                assert(not ScenarioInfo.OpEnded and not ScenarioInfo.PLAYER_CDR:IsDead())
            )lua");
            Require(!mission->dialog.IsOpen() && !mission->results.summary.active &&
                    !s.objectives.items.empty(),"Campaign retry must be playable");
            CapturePanel(".retry.png");
            std::printf("Campaign defeat retry %s tick %d\n",mission->menu.campaign.c_str(),s.sim.mTick);
            ++checkPhase;
            v.library.Verify();
            return;
        }
        Require(checkPhase==0,"Unexpected campaign defeat session");
        // The same simulation task runs on the PC. It only initiates loss.
        // The operation script handles death, scoring and the result dialog.
        stockskirmish::Script(s.sim.mLua,R"lua(
            ForkThread(function()
                while GetGameTick()<80 do WaitTicks(1) end
                local unit=assert(ScenarioInfo.PLAYER_CDR)
                defeatTick=GetGameTick()
                defeatUnit=unit:GetEntityId()
                unit:Kill()
            end)
        )lua");
        auto flag=[&](const char* name) {
            auto* L=s.sim.mLua;
            lua_getglobal(L,"ScenarioInfo");
            lua_getfield(L,-1,name);
            bool value=lua_toboolean(L,-1);
            lua_pop(L,2);
            return value;
        };
        auto number=[&](const char* name) {
            auto* L=s.sim.mLua;
            lua_getglobal(L,name);
            Require(lua_isnumber(L,-1),"Commander loss was not triggered");
            int value=int(lua_tointeger(L,-1));
            lua_pop(L,1);
            return value;
        };
        int ended=-1;
        for (int i=0;i<600 && !mission->dialog.IsOpen() && !s.sim.mStopped;++i) {
            Update(.1);
            if (ended<0 && flag("OpEnded")) ended=s.sim.mTick;
        }
        const int lost=number("defeatTick"),id=number("defeatUnit");
        std::printf("SC2LOSS KILL %d %d\nSC2LOSS ENDED %d %s\n",lost,id,ended,
                    flag("OpVictorious")?"true":"false");
        Require(lost==80 && id==0 && ended==80 && !flag("OpVictorious") &&
                mission->dialog.IsOpen(),"Prime Target commander loss");
        auto* L=s.L;
        stockskirmish::Script(L,R"lua(
            local r=assert(playerSync.operation)
            assert(r.opKey=='SC2_CA_U01' and r.campaignID=='UEF' and r.difficulty==2)
            assert(r.success==false and r.allPrimary==false and r.allSecondary==false)
            local progress=import('/lua/user/prefs.lua').GetFromCurrentProfile('campaign')
            assert(progress.UEF.SC2_CA_U01.success==false and not progress.UEF.SC2_CA_U01.allPrimary)
        )lua");
        lua_getglobal(L,"playerSync");
        lua_getfield(L,-1,"operation");
        const int resultIndex=lua_gettop(L);
        for (auto key:{"opKey","campaignID","difficulty","success","allPrimary","allSecondary"})
            lua_getfield(L,resultIndex,key);
        std::printf("SC2LOSS RESULT %d %s %s %d %s %s %s\n",s.sim.mTick,
                    lua_tostring(L,-6),lua_tostring(L,-5),int(lua_tointeger(L,-4)),
                    lua_toboolean(L,-3)?"true":"false",lua_toboolean(L,-2)?"true":"false",
                    lua_toboolean(L,-1)?"true":"false");
        lua_pop(L,8);
        auto* dialog=mission->dialog.Current();
        auto* notice=dialog?dialog->Find("t_dialog"):nullptr;
        Require(notice && !notice->style.text.empty(),"Missing defeat notice");
        std::printf("Campaign loss result tick %d notice %s\n",s.sim.mTick,notice->style.text.c_str());
        Require(s.sim.mTick==180,"Prime Target result timing");
        Require(mission->dialog.RequestsPause() && controls.paused && s.input.pause.depth==1,
                "Defeat dialog owns a world pause");
        CapturePanel(".defeat.png");
        CampaignResultClick(*dialog,"b_1_1");
        auto& summary=mission->results.summary;
        Require(summary.active && summary.scene,"Failed operation summary");
        for (int i=0;i<12;++i) Update(1./30);
        std::string next;
        auto* advance=summary.scene->Find("btn_nextop");
        Require(!summary.NextOperation(next) && advance && !advance->visible,
                "Defeat must leave the next operation locked");
        CapturePanel(".failed.png");
        CampaignResultClick(*summary.scene,"btn_replayop");
        Require(mission->results.Change(panels.files.change) &&
                panels.files.change.kind==SessionChange::Kind::Restart,"Campaign retry request");
        std::puts("Campaign loss kept the next operation locked and requested a retry");
        ++checkPhase;
        v.library.Verify();
    }

    void CheckCampaign() {
        Require(mission && mission->test && !IsWindowVisible(host.window),"Hidden mission window");
        if (checkWave && mission->menu.campaign=="SC2_CA_U02") {
            CheckOffBaseArrival();
            PanelClick("menu");PanelClick("b_quit");
            CapturePanel(".end.png");
            PanelClick("b_1_2");
            Require(panels.files.change.kind==SessionChange::Kind::Lobby,"Second mission return");
            v.library.Verify();
            return;
        }
        auto* commander=mission->Commander();
        Require(commander && commander->mBlueprint->mBlueprintId=="uul0001","UEF commander in mission");
        std::printf("Campaign player %s tick %d commander %u at %.2f %.2f\n",
                    mission->menu.campaign.c_str(),s.sim.mTick,commander->mId.value,
                    commander->mPosition.x,commander->mPosition.z);
        bool briefing=false,portrait=false;
        bool openingTitle=false;
        for (int i=0;i<30000 && s.sim.mTick<8000 && !s.sim.mStopped;++i) {
            // A display reset blanks the video surfaces. Restore them before
            // stepping the hidden movie clock so this frame can be uploaded.
            if (host.renderer.Test()!=gal::DeviceStatus::Ready) host.Poll();
            Update(.1);
            bool cinematic=mission->movie.Active();
            if (briefing && !cinematic && !openingTitle && mission->nis) {
                for (auto* c:mission->layers.frame->mChildren) {
                    auto* text=dynamic_cast<CMauiText*>(c);
                    if (!text || text->IsHidden() || !text->mNeedsFrameUpdate ||
                        !(text->mRenderPass&MauiLayers::campaign)) continue;
                    const auto& label=text->GetText();
                    if (label.size()<=2 || label.front()!='"' || label.back()!='"') continue;
                    const float x=(c->mLeft.Get()+c->mRight.Get())*.5f;
                    const float y=(c->mTop.Get()+c->mBottom.Get())*.5f;
                    Require(text->mHitTestDisabled && text->mDropShadow && c->mAlpha>0 &&
                            std::abs(x-float(width)*.5f)<=1.f && std::abs(y-float(height)*.5f-125.f)<=1.f,
                            "Campaign screen title style and position");
                    std::printf("Campaign screen title tick %d at %.1f %.1f %s\n",s.sim.mTick,x,y,label.c_str());
                    openingTitle=true;
                    break;
                }
            }
            auto* clip=mission->clip.get();
            if (i%1000==0 || (!cinematic && s.sim.mTick%250==0)) {
                auto* stream=clip?dynamic_cast<CMovie*>(clip->player.get()):nullptr;
                std::printf("Mission tick %d movie %d %s frame %u/%d loop %d hidden %d locked %d tx %u objectives %zu\n",
                    s.sim.mTick,int(cinematic),clip?clip->path.c_str():"",mission->movieFrames,
                    stream?stream->GetNumFrames():0,clip?int(clip->loop):0,int(mission->inactive),
                    int(mission->locked),mission->transmissions,s.objectives.items.size());
            }
            if (cinematic && clip && clip->player && !briefing &&
                mission->movieFrames>=60) {
                CapturePanel(".briefing.png");
                briefing=true;
                if (escapeMovie) {
                    Key(VK_ESCAPE);
                    Require(!clip->playing,"Escape skipped opening movie");
                    std::printf("Campaign movie skipped by Escape\n");
                }
            } else if (!cinematic && !portrait && mission->pip->Visible()) {
                const auto& p=mission->pip->State();
                Require(p.movie && p.movie->playing && p.movie->player && p.movie->player->IsLoaded() &&
                        !p.name->style.text.empty() && !p.dialog->style.text.empty(),"Campaign transmission portrait");
                if (briefing) {
                    // The world input group shares this frame with the two
                    // NIS bitmaps. Its height is the entire viewport.
                    auto& frame=*mission->layers.frame;
                    unsigned bars=0;
                    float top=0,bottom=0;
                    for (auto* child:frame.mChildren) {
                        auto* bar=dynamic_cast<CMauiBitmap*>(child);
                        if (!bar || bar->IsHidden() || bar->mAlpha<=0 ||
                            !(bar->mRenderPass&MauiLayers::campaign) ||
                            bar->GetName()!="Bitmap is solid color ff000000") continue;
                        const float size=bar->mHeight.Get();
                        if (bar->mLeft.Get()!=0 || bar->mRight.Get()!=width ||
                            size<height/10.f || size>=height/2.f) continue;
                        if (bar->mTop.Get()==0) top=size;
                        else if (bar->mBottom.Get()==height) bottom=size;
                        else continue;
                        ++bars;
                    }
                    std::printf("Campaign cinematic layers %u top %.2f bottom %.2f children %zu\n",
                                bars,top,bottom,frame.mChildren.size());
                    Require(mission->nis && bars==2 && top>0 && top==bottom,"Cinematic letterbox");
                }
                if (!briefing && mission->menu.campaign=="SC2_CA_U01")
                    Require(!DrawPanels(),"Campaign command HUD hidden during initial transmission");
                std::printf("Campaign portrait %s %dx%d %d frames\n",p.Path().c_str(),p.movie->player->Width(),
                            p.movie->player->Height(),p.movie->player->GetNumFrames());
                terrainframe::Snapshot shot;
                CapturePanel(".portrait.png",&shot);
                if (briefing && mission->menu.campaign=="SC2_CA_U01" && width*9==height*16) {
                    // Daxil's first transmission. Sample the cloud bank below
                    // the top letterbox, left of the dialogue and above the hills.
                    unsigned warm=0,total=0,dark=255,bright=0;
                    Require(shot.size()==width*height,"Campaign opening frame size");
                    for (unsigned y=height*13/100;y<height*16/100;++y)
                        for (unsigned x=width/25;x<width*11/25;++x) {
                            unsigned rgb=shot[y*width+x];
                            unsigned r=(rgb>>16)&255,g=(rgb>>8)&255,b=rgb&255;
                            if (r>g && g>b) ++warm;
                            dark=std::min(dark,r);
                            bright=std::max(bright,r);
                            ++total;
                        }
                    std::printf("Campaign sky warm %u of %u red %u..%u\n",warm,total,dark,bright);
                    Require(warm>total*3/4 && bright>dark+3,"Campaign sky color and cloud detail");
                }
                portrait=true;
            } else if (!(i%(cinematic?90:20))) Render();
            // The two recorded PC orders are one tick apart. The earlier
            // fight loses a unit. Use the later order for the Survivor route.
            const int inputTick=checkWave?41:40;
            if (mission->readyTick && !s.objectives.items.empty() && !mission->inactive &&
                !mission->locked && !mission->movie.Active() && s.sim.mTick>=inputTick) break;
        }
        std::printf("Campaign input tick %d loaded %d active %d locked %d movie %d paused %d stopped %d dialog %d\n",
                    s.sim.mTick,int(!mission->loading),int(!mission->inactive),int(mission->locked),
                    int(mission->movie.Active()),int(controls.paused),int(s.sim.mStopped),int(mission->dialog.IsOpen()));
        commander=mission->Commander();
        Require(commander && mission->readyTick && !mission->loading && !s.objectives.items.empty() &&
                !mission->inactive && !mission->locked && !s.sim.mStopped && mission->transmissions,"Mission became interactive");
        Require(panels.objectives && !mission->movie.Active() && portrait && DrawPanels(),"Mission HUD");
        Require(briefing==(mission->movieFrames>0),"Campaign movie capture");
        if (briefing && mission->menu.campaign=="SC2_CA_U01")
            Require(openingTitle,"Campaign opening displayed the operation title");
        if (checkCampaignDefeat) { CheckCampaignDefeat();return; }
        stockskirmish::Script(s.sim.mLua,"assert(UIGetTransitionToGame())");
        auto focus=v.controller.Focus();
        std::printf("Campaign camera %.1f %.1f distance %.1f movie frames %u\n",
                    focus.x,focus.z,v.controller.Distance(),mission->movieFrames);
        std::printf("Campaign pose %u %u %.9g %.9g %.9g %.9g %.9g %.9g\n",unsigned(width),unsigned(height),
                    focus.x,focus.y,focus.z,v.controller.Distance(),v.controller.Yaw(),v.controller.Pitch());
        Require(std::hypot(focus.x-commander->mPosition.x,focus.z-commander->mPosition.z)<2 &&
                std::abs(v.controller.Distance()-150)<1,"Opening camera restore");
        Update(0);
        Render(true,output);
        Require(v.scene.Find(commander->mId.value),"Mission commander rendered");
        PanelClick("b_obj_icon_1");
        CapturePanel(".objective.png");
        auto* name=panels.Find("label_objective_name");
        auto* status=panels.Find("label_objective_status");
        auto* popup=panels.Find("g_objective_popup");
        Require(name && status && popup && popup->visible,"Mission objective popup");
        std::printf("Campaign objective %s %s tick %d transmissions %u\n",
                    name->style.text.c_str(),status->style.text.c_str(),s.sim.mTick,mission->transmissions);
        Require(name->style.text=="Primary - Sneak Attack" && status->style.text=="(0/25)",
                "Opening objective title and progress");
        PanelClick("btn_close");
        Require(!popup->visible,"Mission objective close");
        Render(true);
        PanelClick("btn_acu");
        Require(s.driver.mSelection.Contains(commander->mId.value),"Campaign commander selection");
        CapturePanel(".selected.png");
        std::printf("Campaign selected commander %u, %zu entities tick %d\n",
                    commander->mId.value,s.orders.entities.size(),s.sim.mTick);
        auto origin=commander->mPosition;
        auto goal=origin;
        goal.x-=9;
        goal.y=s.sim.mMap->SurfaceHeight(goal.x,goal.z);
        Click(goal,true);
        Require(commander->mQueue && commander->mQueue->First(),"Mission move order");
        auto target=commander->mQueue->First()->Target(s.orders.entities).Position();
        std::printf("Campaign order tick %d type %d target %.9g %.9g %.9g\n",s.sim.mTick,
                    int(commander->mQueue->First()->Type()),target.x,target.y,target.z);
        for (int i=0;i<100 && commander->mQueue->First();++i) Update(.1);
        auto pos=commander->mPosition;
        auto distance=std::hypot(pos.x-origin.x,pos.z-origin.z);
        auto remaining=std::hypot(pos.x-goal.x,pos.z-goal.z);
        std::printf("Campaign move %.2f remaining %.2f tick %d\n",distance,remaining,s.sim.mTick);
        Require(distance>6 && remaining<2,"Mission commander movement");
        CapturePanel(".moved.png");
        if (checkCampaignFiles || checkStartup) return;
        if (checkCombat) CheckCourtyard();
        if (checkWave) { CheckReinforcements();return; }
        PanelClick("menu");
        PanelClick("b_quit");
        Require(panels.hud.ConfirmingExit(),"Mission end confirmation");
        CapturePanel(".end.png");
        PanelClick("b_1_2");
        Require(panels.files.change.kind==SessionChange::Kind::Lobby && !host.quit,"Mission return request");
        v.library.Verify();
    }

    void CheckOrders(UserUnit& tank) {
        Render(true);
        auto currentFire=[&] { return tank.mUnitVariable.mAttributes.mFireState; };
        auto previous=currentFire();
        auto next=previous==FIRESTATE_HoldFire?FIRESTATE_ReturnFire:FIRESTATE_HoldFire;
        PanelClick("orders_firemode");
        PanelClick(next==FIRESTATE_HoldFire?"firemode_holdfire":"firemode_returnfire");
        Require(!panels.hud.ShowingFireOptions(),"Retaliation mode selection");
        for (int i=0;i<20 && currentFire()!=next;++i) Update(.1);
        std::printf("HUD fire mode %d requested %d received %d\n",int(previous),int(next),int(currentFire()));
        Require(currentFire()==next,"Tank fire state");
        auto* commander=s.receiver.FindUnit({0});
        Require(commander && commander->mUnitVariable.mAttributes.mFireState==previous,
                "Commander and tank have different fire modes");
        UserSelection selection;
        selection.try_emplace(commander,commander);
        selection.try_emplace(&tank,&tank);
        s.orders.Select(selection,true);
        CapturePanel(".mixed.png");
        auto* fire=panels.hud.Find("orders_firemode");
        Require(s.view.selected.size()==2 && fire && fire->enabled &&
                fire->style.textures[0]=="/textures/ui/common/pc/10_7/ingame/orders_icons/firemode_mixed_u.dds",
                "Mixed fire icon");
        PanelClick("orders_firemode");
        Render(true);
        Require(panels.hud.ShowingFireOptions(),"Mixed fire choices on redraw");
        Key(VK_OEM_4);
        auto advanced=[&] {
            return currentFire()==EFireState((int(next)+1)%3) &&
                   commander->mUnitVariable.mAttributes.mFireState==EFireState((int(previous)+1)%3);
        };
        for (int i=0;i<20 && !advanced();++i) Update(.1);
        Render(true);
        Require(advanced() && !panels.hud.ShowingFireOptions(),"Left bracket cycles mixed fire modes");
        std::puts("HUD LeftBracket cycled the commander and tank independently");
        PanelClick("orders_firemode");
        PanelClick("firemode_holdground");
        auto both=[&] {
            return currentFire()==FIRESTATE_HoldGround &&
                   commander->mUnitVariable.mAttributes.mFireState==FIRESTATE_HoldGround;
        };
        for (int i=0;i<20 && !both();++i) Update(.1);
        Render(true);
        Require(both() && !panels.hud.ShowingFireOptions() &&
                fire->style.textures[0]=="/textures/ui/common/icons/orders/pc_firemode_ground_u.dds",
                "Shared hold ground order");
        selection.erase(commander);
        s.orders.Select(selection,true);
        Require(s.view.selected.size()==1 && s.driver.mSelection.Contains(tank.mId.value),"Tank reselection");
        Require(s.orders.allowEndMode(false),"World view has no order to retain");
        std::puts("HUD mixed commander and tank switched to Hold Ground");
        auto p=tank.mPosition;
        auto goal=p+gpg::Vector3{-3,0,10};
        goal.y=s.sim.mMap->SurfaceHeight(goal.x,goal.z);
        Render(true);
        PanelClick("orders_move");
        Require(GetUserCommandMode(s.L).name=="order","Move button");
        Require(panels.installed && !s.orders.allowEndMode(false) &&
                s.orders.allowEndMode(true),"World view retains a supported move command");
        auto pixel=s.camera.Project(goal);
        auto* covered=panels.At(int(std::lround(pixel.x)),int(std::lround(pixel.y)));
        if (covered) {
            std::printf("Order blocked by %s at %.0f %.0f\n",covered->name.c_str(),pixel.x,pixel.y);
            Click(goal);
            Require(!tank.mQueue->First() && GetUserCommandMode(s.L).name=="order",
                    "Selection bar consumed move");
            goal=p+gpg::Vector3{-10,0,2};
            goal.y=s.sim.mMap->SurfaceHeight(goal.x,goal.z);
            pixel=s.camera.Project(goal);
        }
        Require(!panels.At(int(std::lround(pixel.x)),int(std::lround(pixel.y))),"Clear move target");
        Click(goal);
        auto* move=tank.mQueue->First();
        Require(move && move->mPending,"Move button prediction");
        auto kind=move->Type();
        Require(kind==UNITCOMMAND_FormMove || kind==UNITCOMMAND_Move,"Tank move button");
        for (int i=0;i<20;++i) Update(.1);
        Render(true);
        auto distance=std::hypot(tank.mPosition.x-p.x,tank.mPosition.z-p.z);
        Require(distance>.1f,"Move from user panel");
        PanelClick("orders_stop");
        for (int i=0;i<30;++i) Update(.1);
        Require(!tank.mQueue->First(),"Stop from user panel");
        Render(true);
        PanelClick("btn_land");
        Require(s.view.selected.size()==1,"Idle land factory");
        auto* owner=dynamic_cast<UserUnit*>(s.view.selected.begin()->second.Get());
        Require(owner && owner->mBlueprint->mBlueprintId=="uub0001","Factory builder shortcut");
        std::printf("HUD tank moved %.2f and stopped, factory %u selected tick %d\n",distance,
                    owner->mId.value,s.sim.mTick);
        construction.Queue(*owner,ai);
    }
    LPARAM ControlPoint(const char* name,int fileRow=0) {
        auto* e=panels.Find(name);
        if (!e) throw std::runtime_error(std::string("Unknown panel button ")+name);
        int x=(e->rect.x0+e->rect.x1)/2,y=(e->rect.y0+e->rect.y1)/2;
        if (panels.files.panel.Visible() && e->name=="lb_manager") {
            auto* list=panels.files.panel.Rows();
            Require(list && list->font && list->Count(),"File list row");
            x=e->rect.x0+6;
            y=e->rect.y0+(2*fileRow+1)*(list->font->height+list->Leading())/2;
            Require(list->Row(float(y))==fileRow,"Save row position");
        }
        auto* hit=panels.At(x,y);
        if (panels.files.panel.Visible() || panels.options.Visible())
            while (hit && hit!=e) hit=static_cast<const ui::Element*>(hit->parent);
        if (hit!=e || x<0 || x>=int(width) || y<0 || y>=int(height)) {
            std::printf("Button %s at %d %d visible %d enabled %d hit %s\n",
                        name,x,y,e->visible,e->enabled,hit?hit->name.c_str():"world");
            throw std::runtime_error("HUD hit testing");
        }
        return MAKELPARAM(x,y);
    }
    void PanelClick(const char* name,bool right=false,unsigned mods=0,int fileRow=0) {
        auto pos=ControlPoint(name,fileRow);
        host.Post(WM_MOUSEMOVE,mods,pos);
        host.Post(right?WM_RBUTTONDOWN:WM_LBUTTONDOWN,mods|(right?MK_RBUTTON:MK_LBUTTON),pos);
        host.Post(right?WM_RBUTTONUP:WM_LBUTTONUP,mods,pos);
        host.Post(WM_CAPTURECHANGED);
        controls.Poll();
    }
    void CapturePanel(const char* suffix,terrainframe::Snapshot* capture=nullptr) {
        auto path=output?std::string(output)+suffix:std::string{};
        Render(true,output?path.c_str():nullptr,capture);
    }
    void CheckPauseOptions(bool accept,bool verifySliders=false,FrontendOptions* video=nullptr) {
        Require(exercise && !IsWindowVisible(host.window) && !controls.paused &&
                !s.sim.mStopped && !panels.Modal(),"Pause options preconditions");
        auto& profile=s.profile.data;
        std::string prefix="profile.profiles."+std::to_string(profile.ReadInt("profile.current",-1))+".options.";
        int before=profile.ReadInt(prefix+"wheel_sensitivity",40);
        auto zoom=[&](int percent) {
            return std::fabs(CameraList::Get().Defaults().settings.zoomAmount-percent*.01f)<.0001f &&
                   std::fabs(v.controller.settings.zoomAmount-percent*.01f)<.0001f;
        };
        Require(zoom(before),"Menu settings reached the active camera");
        const auto tick=s.sim.mTick;
        if (replay) Key(VK_F10);
        else PanelClick("menu");
        PanelClick("b_options");
        auto& view=panels.options;
        Require(view.Visible() && controls.paused && !panels.hud.MenuVisible() && InputLocked() &&
                !WaitingForRestoredWorld(),"Open PC options from pause");
        Update(.2);
        Require(tick==s.sim.mTick,"Options pause time");
        PanelClick("btn_controls");
        // Pressing the middle of the bar changes the pending value. Exercise
        // window exit on the Cancel path so Apply still tests a single step
        // from the saved sensitivity.
        if (!accept) {
            auto pt=ControlPoint("controls_1_statusbar");
            Require(!host.UseWindowCapture(WM_LBUTTONDOWN,pt) &&
                    !host.UseWindowCapture(WM_LBUTTONDBLCLK,pt),"Pause bar has scene capture only");
            host.Post(WM_MOUSEMOVE,0,pt);
            host.Post(WM_LBUTTONDOWN,MK_LBUTTON,pt);
            controls.Poll();
            Require(view.BarPressed() && panels.panelButtons,"Pause slider press");
            host.Post(WM_MOUSELEAVE);
            controls.Poll();
            Require(!panels.panelButtons && !view.BarPressed(),"Leaving the window cleared the slider press");
        }
        PanelClick("controls_1_rightarr");
        PanelClick("controls_2_btn");
        Require(view.Find("dropdown_listbox") && view.Find("dropdown_listbox")->visible,"Pause dropdown");
        Key(VK_ESCAPE);
        Require(view.Visible() && view.Find("dropdown_listbox")->visible,"Escape leaves pause dropdown open");
        // The empty part of the options panel leaves the list open on PC.
        auto outside=MAKELPARAM(int(width)/2-129,int(height)/2+104);
        host.Post(WM_MOUSEMOVE,0,outside);
        host.Post(WM_LBUTTONDOWN,MK_LBUTTON,outside);
        host.Post(WM_LBUTTONUP,0,outside);
        host.Post(WM_CAPTURECHANGED);
        controls.Poll();
        Require(view.Visible() && view.Find("dropdown_listbox")->visible,"Panel keeps pause options list");
        PanelClick("controls_2_btn");
        Require(view.Visible() && !view.Find("dropdown_listbox")->visible,"Pause dropdown close");
        PanelClick("controls_4_btn");
        Require(view.Find("scrollbar_down"),"Pause bindings page");
        PanelClick("scrollbar_down");
        if (accept || mission) CapturePanel(".pause_bindings.png");
        {
            auto* target=view.Find("scrollbar");
            Require(target && target->visible,"Pause binding scrollbar");
            auto& bar=target->style.widget.Scroll();
            const auto& r=target->rect;
            const auto thumb=bar.Measure(r,bar.GetRange());
            const auto grab=MAKELPARAM((r.x0+r.x1)/2,int((thumb.first+thumb.last)*.5f));
            Require(!host.captureOnPress || host.UseWindowCapture(WM_LBUTTONDOWN,grab),
                    "Pause scrollbar keeps window capture");
            host.Post(WM_MOUSEMOVE,0,grab);
            host.Post(WM_LBUTTONDOWN,MK_LBUTTON,grab);
            controls.Poll();
            Require(bar.dragging && panels.panelButtons,"Pause thumb capture");
            host.Post(WM_CAPTURECHANGED);
            controls.Poll();
            Require(!bar.dragging && !panels.panelButtons && view.Visible(),
                    "Lost capture releases pause thumb without a button up");
        }
        Key(VK_ESCAPE);
        Require(view.Find("b_ok"),"Bindings remain open on Escape");
        PanelClick("b_ok");
        PanelClick("btn_video");
        PanelClick("video_5_btn");
        Require(view.Find("videoadv_6_btn"),"Pause advanced page");
        auto label=[&](const char* key) {
            auto* e=view.Find(key);
            if (!e || e->style.text.empty() || e->style.text.find("<LOC ")!=std::string::npos)
                throw std::runtime_error(std::string("Unlocalized pause option ")+key);
            return e->style.text;
        };
        for (int i=1;i<=8;++i) label(("videoadv_"+std::to_string(i)+"_value").c_str());
        // Exercise values different from the frame library's 4x/zero-skip
        // defaults, including a second VM opened from the same profile.
        const unsigned limit=host.MaxAnisotropy();
        const unsigned filtering=limit>=8?8:limit>=2?2:1;
        if (video) {
            auto pick=[&](int item,int row) {
                auto key="videoadv_"+std::to_string(item);
                PanelClick((key+"_btn").c_str());
                auto* target=video->menu.list;
                auto* list=target?video->List(*target):nullptr;
                Require(list && target->visible && list->font && row>=0 && row<list->Count(),"Advanced choices");
                auto choice=list->items[row];
                int x=target->rect.x0+6;
                int y=int(target->rect.y0+(row-int(list->first)+.5f)*(list->font->height+list->Leading()));
                Require(list->Row(float(y))==row && view.Pick(x,y)==target,"Advanced dropdown hit");
                auto point=MAKELPARAM(x,y);
                host.Post(WM_MOUSEMOVE,0,point);
                host.Post(WM_LBUTTONDOWN,MK_LBUTTON,point);
                host.Post(WM_LBUTTONUP,0,point);
                host.Post(WM_CAPTURECHANGED);
                controls.Poll();
                Require(!video->menu.dropdownOwner && label((key+"_value").c_str())==choice,
                        "Advanced dropdown selection");
            };
            pick(2,accept?0:2); // low texture detail, then cancel high
            pick(3,accept?2:0); // medium shadows, then cancel off
            pick(4,accept?2:0); // high water, then cancel low
            if (filtering>1) pick(6,accept?(filtering==8?3:1):0);
        }
        if (accept || mission) CapturePanel(".pause_advanced.png");
        Key(VK_ESCAPE);
        Require(view.Find("videoadv_1_btn"),"Advanced video remains open on Escape");
        PanelClick("b_accept");
        PanelClick("btn_sound");
        Require(label("sound_6_value")=="Medium","Default PC audio fidelity");
        std::array<const char*,5> names{"master","SoundFX","UI","music","VO"};
        std::array<float,5> volumes{};
        auto& sound=SoundManager::Get();
        const bool mixing=verifySliders && PlayerAudio::Enabled();
        auto checkVolumes=[&] {
            for (size_t i=0;i<names.size();++i) {
                float value=sound.CategoryVolume(names[i]);
                if (!(volumes[i]>0 && std::fabs(value-volumes[i]*.9f)<.0001f)) {
                    std::printf("Volume %s started %.4f now %.4f\n",names[i],volumes[i],value);
                    throw std::runtime_error("Pause option mixer volume");
                }
            }
        };
        if (verifySliders) {
            stockskirmish::Script(s.L,R"lua(
                assert(type(SetVolume)=='function' and type(GetVolume)=='function')
                assert(type(PlayVoice)=='function' and type(ForkThread)=='function')
            )lua");
            if (mixing) for (size_t i=0;i<names.size();++i) volumes[i]=sound.CategoryVolume(names[i]);
            for (auto* name:{"sound_1_leftarr","sound_2_leftarr","sound_3_leftarr","sound_4_leftarr"})
                PanelClick(name);
            if (mixing) checkVolumes();
        }
        if (accept || mission) CapturePanel(".pause_sound.png");
        PanelClick(accept?"b_accept":"b_cancel");
        int after=profile.ReadInt(prefix+"wheel_sensitivity",40);
        Require(!view.Visible() && !panels.Modal() && !controls.paused && !panels.files.change &&
                s.sim.mTick==tick && !lua_gettop(s.L),"Exit PC options");
        Require(after==before+(accept?5:0) && zoom(after),"Pause options wheel sensitivity and camera zoom");
        if (video) {
            Render(true);
            unsigned samplers=0;
            for (auto& pair:v.library.Presets().samplers) {
                bool used=false;
                for (auto& field:pair.second) {
                    if ((field.state==D3DSAMP_MINFILTER || field.state==D3DSAMP_MAGFILTER) &&
                        field.extra==D3DTEXF_ANISOTROPIC) {
                        Require(field.value==(filtering>1?D3DTEXF_ANISOTROPIC:D3DTEXF_LINEAR),"Sampler filter");
                        used=true;
                    } else if (used && field.state==D3DSAMP_MAXANISOTROPY) {
                        Require(field.value==filtering,"Sampler anisotropy");
                        ++samplers;
                        break;
                    }
                }
            }
            std::printf("Advanced %s shadows %u water %d texture skip %u filter %u samplers %u tick %d\n",
                        accept?"accepted":"retained",shadows.Layout().color.width,water.Quality(),
                        v.device.GetSkipLevels(),filtering,samplers,s.sim.mTick);
            Require(profile.ReadInt(prefix+"texture_level",-1)==2 &&
                    profile.ReadInt(prefix+"shadow_quality",-1)==2 &&
                    profile.ReadInt(prefix+"water_fidelity",-1)==3 &&
                    profile.ReadInt(prefix+"anisotropic_filtering",1)==int(filtering) &&
                    v.device.GetSkipLevels()==2 && shadows.Layout().color.width==2048 && water.Quality()==3 &&
                    (filtering==1 || samplers>0) && s.sim.mTick==tick,"Retained advanced graphics");
        }
        if (verifySliders) {
            if (mixing) checkVolumes();
            for (auto* key:{"master_volume","fx_volume","music_volume","vo_volume"})
                Require(profile.ReadInt(prefix+key,-1)==90,"Saved volume option");
            if (mixing) std::puts("Pause mixer verified five categories at 90 percent");
            else std::puts("Pause volume settings stored without an audio device");
        }
        std::printf("Paused options %s tick %d wheel %d to %d\n",accept?"accepted":"cancelled",
                    tick,before,after);
    }

    // Use the same hidden viewport, graph and input pump as the waypoint
    // drag. Only the MAUI clock runs during the confirmation flashes.
    void CheckPatrol(UserUnit& commander) {
        auto& text=panels.unitText;
        auto& queue=*commander.mQueue;
        const auto tick=s.sim.mTick;
        auto at=[&](int index) { return queue.Commands()[index].Get(); };
        auto pixel=[&](gpg::Vector3 pos) {
            auto p=s.camera.Project(pos);
            return MAKELPARAM(std::lround(p.x),std::lround(p.y));
        };
        auto move=[&](float dx,float dz,bool append) {
            auto point=commander.mPosition;
            point.x+=dx;
            point.z+=dz;
            point.y=s.sim.mMap->SurfaceHeight(point.x,point.z);
            auto xy=pixel(point);
            WPARAM mods=append?MK_SHIFT:0;
            host.Post(WM_MOUSEMOVE,mods,xy);
            host.Post(WM_RBUTTONDOWN,mods|MK_RBUTTON,xy);
            host.Post(WM_RBUTTONUP,mods,xy);
            controls.Poll();
        };
        auto label=[&]() -> CMauiText* {
            for (auto* child:text.frame->mChildren)
                if (child->mRenderPass==text.pass && !child->mDestroyed)
                    if (auto* item=dynamic_cast<CMauiText*>(child)) return item;
            return nullptr;
        };
        auto check=[&](const char* value,unsigned color) {
            auto* item=label();
            Require(item && item->GetText()==value && !item->IsHidden() && item->mTextColor==color &&
                    item->mLeft.Get()==float(controls.x+16) && item->mTop.Get()==float(controls.y),value);
        };
        auto hover=[&](LPARAM position) {
            host.Post(WM_MOUSEMOVE,MK_SHIFT,position);
            controls.Poll();
        };
        host.Post(WM_SYSKEYDOWN,VK_MENU);
        move(8,0,false);
        host.Post(WM_KEYDOWN,VK_SHIFT);
        move(8,7,true);
        host.Post(WM_SYSKEYUP,VK_MENU);
        move(-6,7,true);
        Require(queue.Count()==3 && at(0)->Type()==UNITCOMMAND_FormAggressiveMove &&
                at(1)->Type()==UNITCOMMAND_FormAggressiveMove && at(2)->Type()==UNITCOMMAND_FormMove &&
                !controls.keys[VK_MENU] && controls.keys[VK_SHIFT],"Alt and Shift move orders");
        std::printf("HUD route %d %d %d\n",int(at(0)->Type()),int(at(1)->Type()),int(at(2)->Type()));
        for (unsigned i=0;i<3;++i) {
            auto* order=at(i);
            auto p=order->Target(s.orders.entities).Position();
            std::printf("HUD waypoint %u %s %.9g %.9g\n",i+1,UnitCommandName(order->Type()),p.x,p.z);
        }
        host.Post(WM_KEYUP,VK_SHIFT);
        Key('S');
        std::printf("HUD Alt right click, Shift-Alt append and Shift move at tick %d\n",tick);
        move(8,0,false);
        host.Post(WM_KEYDOWN,VK_SHIFT);
        move(8,7,true);
        move(-6,7,true);
        Render(true);
        Require(queue.Count()==3 && s.input.ActiveGraph() && text.frame,"Three patrol waypoints");
        auto middle=pixel(at(1)->Target(s.orders.entities).Position());
        auto last=pixel(at(2)->Target(s.orders.entities).Position());
        hover(last);
        Require(!s.input.canConvert && !label() &&
                s.cursorState.current.hoveredCommand==unsigned(at(2)->mConstant.mId),
                "Last waypoint has no following move");
        hover(middle);
        Require(s.input.canConvert,"Eligible middle waypoint");
        check("Right-click to convert moves into patrol",~0u);
        CapturePanel(".patrol-right.png");
        Key('M');
        hover(MAKELPARAM(LOWORD(middle)+1,HIWORD(middle)));
        check("Left-click to convert moves into patrol",~0u);
        CapturePanel(".patrol-left.png");
        host.Post(WM_LBUTTONDOWN,MK_SHIFT|MK_LBUTTON,middle);
        controls.Poll();
        Require(queue.Count()==3 && at(0)->Type()==UNITCOMMAND_FormMove &&
                at(1)->Type()==UNITCOMMAND_FormPatrol && at(2)->Type()==UNITCOMMAND_FormPatrol &&
                !s.input.EditDrag(),"Convert the final two moves to patrol");
        auto* flash=label();
        check("Patrol Initiated to location!",0xff00ff00);
        text.Advance(.125f);
        CapturePanel(".patrol.png");
        host.Post(WM_LBUTTONUP,MK_SHIFT,middle);
        hover(last);
        for (int i=1;i<=24;++i) {
            text.Advance(.125f);
            Require(label()==flash && flash->IsHidden()==bool((i/3)%2),"Patrol flash interval");
        }
        text.Advance(.125f);
        Require(!label() && !text.Active(),"Patrol confirmation expiry");
        host.Post(WM_KEYUP,VK_SHIFT);
        controls.Poll();
        if (!GetUserCommandMode(s.L).name.empty()) Key(VK_ESCAPE);
        Key('S');
        Render();
        Require(s.sim.mTick==tick && !s.input.ActiveGraph() && !lua_gettop(s.L) &&
                !panels.hud.MenuVisible(),"Patrol controls released");
        std::printf("HUD patrol prompts and timed confirmation tick %d moves 1 patrols 2\n",tick);
    }
    void CheckRoute(UserUnit& commander) {
        const auto start=commander.mPosition;
        auto target=start;
        target.x+=8;
        auto screen=[&](gpg::Vector3 point) {
            auto pixel=s.camera.Project(point);
            return MAKELPARAM(std::lround(pixel.x),std::lround(pixel.y));
        };
        auto first=screen(target);
        host.Post(WM_KEYDOWN,VK_SHIFT);
        host.Post(WM_MOUSEMOVE,MK_SHIFT,first);
        host.Post(WM_RBUTTONDOWN,MK_SHIFT|MK_RBUTTON,first);
        host.Post(WM_RBUTTONUP,MK_SHIFT,first);
        controls.Poll();
        auto* command=commander.mQueue->Last();
        Require(command && command->mPending && command->Type()==UNITCOMMAND_FormMove,
                "Order graph move prediction");
        auto id=unsigned(command->mConstant.mId);
        auto initial=command->Target(s.orders.entities).Position();
        Render(true);
        auto* graph=s.input.ActiveGraph().get();
        Require(graph && graph->Find(*command) && graph->Lines().size() && !orders.Labels(),
                "Order graph and default ETA option");
        stockskirmish::Script(s.L,"assert(world.showPings) import('/lua/user/prefs.lua').SetOption('display_eta',true)");
        Require(GetUserOption(s.L,"display_eta") && s.profile.data.SavePending(),"Enable profile ETA");
        auto hit=screen(initial);
        host.Post(WM_MOUSEMOVE,MK_SHIFT,hit);
        controls.Poll();
        Require(s.cursorState.current.hoveredCommand==id,"Graph command hit");
        CapturePanel(".route.png");
        Require(orders.Labels()>0,"Visible ETA label");
        host.Post(WM_LBUTTONDOWN,MK_SHIFT|MK_LBUTTON,hit);
        target.z+=5;
        auto last=screen(target);
        host.Post(WM_MOUSEMOVE,MK_SHIFT|MK_LBUTTON,last);
        controls.Poll();
        auto* node=graph->Find(*command);
        Require(s.input.EditDrag() && node && node->dragging,"Drag captured");
        Render(true);
        auto goal=node->Position();
        Require(std::fabs(initial.z-goal.z)>2 && command->Target(s.orders.entities).Position().z==initial.z,
                "Dragged position isolated from order");
        host.Post(WM_KEYUP,VK_SHIFT);
        controls.Poll();
        Render();
        Require(s.input.ActiveGraph().get()==graph && node->dragging,"Captured graph survives Shift up");
        host.Post(WM_KEYDOWN,VK_SHIFT);
        controls.Poll();
        Render();
        Require(s.input.ActiveGraph().get()==graph,"Restore captured graph");
        host.Post(WM_LBUTTONUP,MK_SHIFT,last);
        controls.Poll();
        Require(!s.input.EditDrag() && !node->dragging &&
                std::fabs(command->Target(s.orders.entities).Position().z-goal.z)<.1f,"Edited move order");
        host.Post(WM_KEYUP,VK_SHIFT);
        controls.Poll();
        Render();
        Require(!s.input.ActiveGraph(),"Release command graph");
        stockskirmish::Script(s.L,"assert(world.showPings==false) import('/lua/user/prefs.lua').SetOption('display_eta',false)");
        Require(!GetUserOption(s.L,"display_eta"),"Disable profile ETA");
        std::printf("Shift order %u dragged %.2f to %.2f and released\n",id,initial.z,goal.z);
        Key('S');
    }
    void CheckBuildOrder(UserCommand& build) {
        host.Post(WM_KEYDOWN,VK_SHIFT);
        controls.Poll();
        CapturePanel(".order.png");
        auto graph=s.input.ActiveGraph();
        auto* node=graph?graph->Find(build):nullptr;
        Require(node && node->ghost && orders.ModelDraws() && hud.BuildCount(),
                "Queued building preview and footprint");
        std::printf("Queued building %u model draws, %u footprints\n",orders.ModelDraws(),hud.BuildCount());
        const auto queuedTick=s.sim.mTick;
        const auto models=orders.ModelDraws();
        const auto footprints=hud.BuildCount();
        graph.reset();
        // The active Shift overlay has a separate set of default-pool
        // buffers from the uncommitted preview under the pointer.
        host.ExerciseReset();
        Render(true);
        graph=s.input.ActiveGraph();
        node=graph?graph->Find(build):nullptr;
        Require(node && node->ghost && orders.ModelDraws()==models &&
                hud.BuildCount()==footprints && s.sim.mTick==queuedTick,
                "Restore queued model and footprint without advancing the simulation");
        std::puts("Queued building restored after display reset");
        graph.reset();
        host.Post(WM_KEYUP,VK_SHIFT);
        controls.Poll();
        Render();
        Require(!s.input.ActiveGraph() && !orders.ModelDraws(),"Queued models released");
    }
    void CheckScreenshot(const char* suffix) {
        auto& dump=draw::FrameDump::Get();
        Require(!dump.Active() && !IsWindowVisible(host.window),"Screenshot preconditions");
        auto previous=screenshot;
        host.Post(WM_KEYDOWN,VK_CONTROL);
        host.Post(WM_KEYDOWN,'F');
        controls.Poll();
        Require(dump.remaining==1 && dump.directory=="screenshots","PC screenshot shortcut");
        auto pending=dump;
        auto name=pending.NextName();
        terrainframe::Snapshot expected;
        CapturePanel(suffix,&expected);
        Require(!dump.Active() && dump.outputFrameNumber==pending.outputFrameNumber &&
                screenshot && (!previous || previous==screenshot),"Single screenshot and surface reuse");
        host.Post(WM_KEYDOWN,'F',1L<<30);
        host.Post(WM_KEYUP,'F');
        host.Post(WM_KEYUP,VK_CONTROL);
        controls.Poll();
        Require(!dump.Active() && !controls.keys[VK_CONTROL],"Screenshot ignores held key");
        CheckBitmap(host,name,expected);
    }
    void CheckPanels(UserUnit& commander) {
        auto tick=s.sim.mTick;
        auto& ui=panels.hud;
        const auto& status=ui.Status();
        std::printf("HUD clock %s mass %s energy %s units %s minimap %u ACU %d engineers %zu\n",
                    status.clock.c_str(),status.mass.c_str(),status.energy.c_str(),status.units.c_str(),
                    panels.map.IconCount(),ui.Find("btn_acu")->enabled,
                    ui.BuildersFor(*ui.Find("btn_eng")).size());
        Require(!status.clock.empty() && !status.mass.empty() && !status.energy.empty() &&
                ui.CommandsVisible() && ui.MapVisible() && panels.map.IconCount()>=3,"Live HUD");
        CheckScreenshot(".commander.png");
        construction.Tabs();
        PanelClick("menu");
        Update(.25);
        Require(ui.MenuVisible() && controls.paused && s.sim.mTick==tick,"Menu pause");
        CapturePanel(".menu.png");
        PanelClick("b_save");
        Require(panels.files.panel.Visible() && controls.paused,"Save panel");
        Key(VK_ESCAPE);
        Require(panels.files.panel.Visible() && controls.paused,"Escape keeps Save open");
        PanelClick("b_03");
        Require(!panels.files.panel.Visible() && !ui.MenuVisible() && !controls.paused,"Cancel save");
        PanelClick("menu");
        PanelClick("b_resume",true);
        Key('A');
        Click(commander.mPosition,true);
        Require(ui.MenuVisible() && !host.quit && GetUserCommandMode(s.L).name.empty() &&
                !commander.mQueue->First() && s.driver.mSelection.Contains(0),"Menu blocked world input");
        PanelClick("b_quit");
        Require(ui.ConfirmingExit() && !host.quit,"End confirmation");
        CapturePanel(".confirm.png");
        PanelClick("b_2_2");
        Require(!ui.ConfirmingExit() && ui.MenuVisible() && !host.quit,"Return to menu");
        PanelClick("b_resume");
        Require(!ui.MenuVisible() && !controls.paused,"Resume button");
        Key(VK_PAUSE);
        Key(VK_F10);
        Require(ui.MenuVisible() && controls.paused && s.input.pause.depth==2,"F10 menu over manual pause");
        stockskirmish::Script(s.L,"SessionTogglePause() assert(SessionIsPaused())");
        Key(VK_ESCAPE);
        Require(ui.MenuVisible() && controls.paused,"Escape preserves the pause menu");
        Key(VK_F10);
        Require(!ui.MenuVisible() && controls.paused && s.input.pause.depth==1,"Preserve existing pause");
        Key(VK_PAUSE);
        stockskirmish::Script(s.L,"assert(not SessionIsPaused() and not SessionIsCampaign())");
        Key('A');
        Require(GetUserCommandMode(s.L).name=="order","Attack mode before Escape");
        Key(VK_ESCAPE);
        Require(GetUserCommandMode(s.L).name.empty() && s.driver.mSelection.Contains(0) &&
                !ui.MenuVisible() && !controls.paused && !host.quit,"Escape cancels order first");
        Key(VK_ESCAPE);
        Require(!ui.MenuVisible() && !controls.paused && s.view.selected.empty() && !host.quit,
                "Escape clears selection");
        Key(VK_ESCAPE);
        Require(!ui.MenuVisible() && !controls.paused && s.view.selected.empty() && !host.quit,
                "Idle Escape leaves the world active");
        Render(true);
        PanelClick("btn_acu");
        Render(true);
        Require(s.driver.mSelection.Contains(0) && tick==s.sim.mTick,"Select commander after Escape");
        std::puts("HUD Escape cancelled order then cleared selection and stayed in game");
        auto center=ControlPoint("map_image");
        PanelClick("b_minimap");
        Require(!ui.MapVisible() && !ui.At(LOWORD(center),HIWORD(center)),"Minimap close");
        Render(true);
        PanelClick("b_minimap");
        Require(ui.MapVisible() && center==ControlPoint("map_image"),"Minimap open");
        auto dest=MAKELPARAM(LOWORD(center)+14,HIWORD(center)-9);
        auto expected=draw::MiniMap::WorldAt(*s.sim.mMap,ui.MapRect(),
                                           {float(LOWORD(dest)),float(HIWORD(dest))});
        host.Post(WM_MOUSEMOVE,0,center);
        host.Post(WM_LBUTTONDOWN,MK_LBUTTON,center);
        host.Post(WM_MOUSEMOVE,MK_LBUTTON,dest);
        host.Post(WM_LBUTTONUP,0,dest);
        host.Post(WM_CAPTURECHANGED);
        controls.Poll();
        auto target=v.controller.Focus();
        Require(std::hypot(expected.x-target.x,expected.y-target.z)<.1f &&
                !commander.mQueue->First() && s.driver.mSelection.Contains(0),"Minimap drag");
        std::printf("HUD minimap +14 -9 expected %.6f %.6f actual %.6f %.6f\n",expected.x,expected.y,target.x,target.z);
        FocusTestCommander();
        auto button=ControlPoint("menu");
        auto middle=MAKELPARAM(int(width)/2,int(height)/2);
        host.Post(WM_LBUTTONDOWN,MK_LBUTTON,button);
        controls.Poll();
        Require(ui.MenuVisible() && controls.paused,"HUD menu acts on press");
        host.Post(WM_MOUSEMOVE,MK_LBUTTON,middle);
        host.Post(WM_LBUTTONUP,0,middle);
        host.Post(WM_CAPTURECHANGED);
        controls.Poll();
        Require(ui.MenuVisible() && s.driver.mSelection.Contains(0),"Moving after a HUD press");
        // Menu buttons use click (22), unlike direct HUD actions (5).
        // Dragging off Options before release cancels just that button.
        host.Post(WM_LBUTTONDOWN,MK_LBUTTON,ControlPoint("b_options"));
        host.Post(WM_MOUSEMOVE,MK_LBUTTON,middle);
        host.Post(WM_LBUTTONUP,0,middle);
        host.Post(WM_CAPTURECHANGED);
        controls.Poll();
        Require(ui.MenuVisible() && !panels.options.Visible() &&
                s.driver.mSelection.Contains(0),"Cancelled panel press");
        PanelClick("b_resume");
        Require(!ui.MenuVisible() && !controls.paused,"Resume after menu gesture");
        auto checkTooltip=[&](const char* button,const char* expected) {
            host.Post(WM_MOUSEMOVE,0,ControlPoint(button));
            controls.Poll();
            Render(true);
            auto* caption=ui.Find("label_order_tooltip");
            if (!caption->visible || caption->style.text!=expected)
                throw std::runtime_error(std::string(button)+" tooltip expected "+expected+
                                         " got "+caption->style.text);
            Require(!ui.Find("grp_cmd_res_ttip")->visible,"Unexpected order price");
        };
        checkTooltip("orders_attack","[A] Attack");
        Require(ui.KeepsWorldHover(nullptr) && ui.KeepsWorldHover(ui.Find("orders_attack")) &&
                ui.KeepsWorldHover(ui.Find("orders_firemode")) &&
                !ui.KeepsWorldHover(ui.Find("btn_acu")) &&
                !ui.KeepsWorldHover(ui.Find("b_research")),"Unit card over command buttons");
        for (auto* name:{"orders_attack","btn_acu","menu","b_minimap","b_research","buildbar_slot1"}) {
            auto* target=ui.Find(name);
            Require(target && ui.WheelToWorld(*target),"World zoom above HUD controls");
        }
        for (auto* name:{"map_image","b_mass_tooltip","b_energy_tooltip","b_unitcap_tooltip"}) {
            auto* target=ui.Find(name);
            Require(target && !ui.WheelToWorld(*target),"Block zoom over map and economy readouts");
        }
        PanelClick("orders_attack");
        Require(GetUserCommandMode(s.L).name=="order","Attack button");
        Key(VK_ESCAPE);
        PanelClick("orders_patrol");
        Require(GetUserCommandMode(s.L).name=="order","Patrol button");
        Key(VK_ESCAPE);
        PanelClick("orders_assist");
        Require(GetUserCommandMode(s.L).name=="order","Assist button");
        Key(VK_ESCAPE);
        auto checkExtra=[&](const char* slot,const char* name) {
            PanelClick(slot);
            auto mode=GetUserCommandMode(s.L);
            Require(mode.name=="order" && mode.data.Push(),"Commander order mode");
            lua_getfield(s.L,-1,"name");
            bool ok=lua_isstring(s.L,-1) && std::string(lua_tostring(s.L,-1))==name;
            lua_pop(s.L,2);
            Require(ok,name);
            Key(VK_ESCAPE);
            Require(GetUserCommandMode(s.L).name.empty(),"Cancel commander order mode");
        };
        checkTooltip("orders_abil_01","[E] Reclaim");
        checkTooltip("orders_abil_05","[C] Capture");
        checkTooltip("orders_abil_06","[R] Repair");
        checkExtra("orders_abil_01","RULEUCC_Reclaim");
        checkExtra("orders_abil_05","RULEUCC_Capture");
        checkExtra("orders_abil_06","RULEUCC_Repair");
        std::puts("HUD extra orders Reclaim, Capture, Repair passed");
        PanelClick("orders_firemode");
        Require(ui.ShowingFireOptions(),"Fire options");
        Render(true);
        checkTooltip("firemode_holdfire","Hold Fire");
        checkTooltip("firemode_holdground","Ground Fire");
        checkTooltip("firemode_returnfire","Return Fire");
        std::puts("HUD fire options Hold Fire, Ground Fire, Return Fire passed");
        Key(VK_ESCAPE);
        Require(!ui.ShowingFireOptions() && !ui.MenuVisible(),"Close fire options");
        PanelClick("btn_eng");
        Require(!s.driver.mSelection.Contains(0) && s.view.selected.size()==1,"Idle engineer button");
        auto* engineer=ui.Find("btn_eng");
        Require(engineer && ui.BuildersFor(*engineer).size()==2,"Two idle engineers");
        auto ids=ui.BuildersFor(*engineer);
        Require(ids[0]<ids[1] && s.driver.mSelection.Contains(ids[0]),"First idle engineer");
        Render(true);
        PanelClick("btn_eng");
        Require(s.view.selected.size()==1 && s.driver.mSelection.Contains(ids[1]),"Next idle engineer");
        Render(true);
        PanelClick("btn_eng");
        Require(s.view.selected.size()==1 && s.driver.mSelection.Contains(ids[0]),"Wrap idle engineers");
        std::printf("HUD idle engineers %u, %u, %u before resuming commander\n",ids[0],ids[1],ids[0]);
        Render(true);
        PanelClick("btn_acu");
        Require(s.driver.mSelection.Contains(0) && s.view.selected.size()==1,"Commander button");
        FocusTestCommander();
        Require(s.sim.mTick==tick && !controls.paused && !host.quit && !commander.mQueue->First() &&
                GetUserCommandMode(s.L).name.empty() && !lua_gettop(s.L),"HUD did not issue orders");
        std::printf("HUD menu, confirmation, pause, minimap drag, builders and orders passed at tick %d\n",tick);
    }
    void CheckKeyboard() {
        stockskirmish::Script(s.L,
            "local a=import('/lua/keymap/keymapper.lua').GetKeyMappings() "
            "assert(a.A and a.A.action and a.Q.keyRepeat and a['Shift-A']) "
            "assert(type(InternalCreateWldUIProvider)=='function') "
            "ConExecute('LUA __key_probe = 1') assert(__key_probe==1) __key_probe=nil");
        // Take the same path as the player, including key repeat and
        // the ability checks in the stock StartCommandMode command.
        auto name=[&](const char* expected) {
            auto order=GetUserCommandMode(s.L);
            auto field=LuaRawField(order.data,"name");
            Require(order.name=="order" && field.Push(),"Order keyboard activation");
            auto* value=lua_tostring(s.L,-1);
            bool ok=value && !std::strcmp(value,expected);
            lua_pop(s.L,1);
            Require(ok,expected);
            std::printf("HUD mode %s\n",expected);
        };
        host.Post(WM_KEYDOWN,'A');
        host.Post(WM_KEYDOWN,'A',1L<<30);
        host.Post(WM_KEYUP,'A');
        controls.Poll();
        name("RULEUCC_Attack");
        Key('A');
        Require(GetUserCommandMode(s.L).name.empty(),"Repeat attack toggles off");
        ModifiedKey(VK_SHIFT,'P');
        name("RULEUCC_Patrol");
        Key(VK_ESCAPE);
        for (auto [key,cap]:{std::pair{'R',"RULEUCC_Repair"},{'C',"RULEUCC_Capture"},
                             {'E',"RULEUCC_Reclaim"},{'M',"RULEUCC_Move"}}) {
            Key(key);
            name(cap);
            Key(VK_ESCAPE);
        }
        ModifiedKey(VK_SHIFT,'M');
        name("RULEUCC_Move");
        Key(VK_ESCAPE);
        auto start=v.controller.TargetDistance();
        std::printf("HUD limits %.9g %.9g\n",v.controller.settings.nearZoom,v.controller.MaxDistance());
        host.Post(WM_KEYDOWN,'Q');
        controls.Poll();
        auto in=v.controller.TargetDistance();
        host.Post(WM_KEYDOWN,'Q',1L<<30);
        host.Post(WM_KEYUP,'Q');
        controls.Poll();
        auto twice=v.controller.TargetDistance();
        Key('W');
        Require(in<start && twice<in && v.controller.TargetDistance()>twice && !controls.paused,
                "Stock camera keys and repeat");
        std::printf("HUD zoom %.9g %.9g %.9g %.9g\n",start,in,twice,v.controller.TargetDistance());
        FocusTestCommander();
        Require(!lua_gettop(s.L) && !panels.hud.MenuVisible(),"Console command stack balance");
        std::printf("Stock hotkeys for attack, patrol, repair, capture, reclaim, move and zoom passed\n");
    }
    void ReportGroup(const char* action) {
        std::printf("HUD selection %s %zu %d %d %d\n",action,s.view.selected.size(),
                    int(s.driver.mSelection.Contains(0)),int(s.driver.mSelection.Contains(1)),
                    int(s.driver.mSelection.Contains(2)));
    }
    void CheckGroups() {
        auto& ui=panels.hud;
        auto mixed=[&] {
            // The opening viewport includes the commander and its two
            // engineers. Enclose their projected positions with a drag.
            int x0=int(width),y0=int(height),x1=0,y1=0;
            for (unsigned id=0;id<3;++id) {
                auto* unit=s.receiver.FindUnit({id});
                Require(unit,"Unit for box selection");
                auto point=s.camera.Project(unit->mPosition);
                x0=std::min(x0,int(point.x)-60);y0=std::min(y0,int(point.y)-100);
                x1=std::max(x1,int(point.x)+60);y1=std::max(y1,int(point.y)+50);
            }
            host.Post(WM_MOUSEMOVE,0,MAKELPARAM(x0,y0));
            host.Post(WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x0,y0));
            host.Post(WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(x1,y1));
            host.Post(WM_LBUTTONUP,0,MAKELPARAM(x1,y1));
            host.Post(WM_CAPTURECHANGED);
            controls.Poll();
            Render(true);
            Require(s.view.selected.size()==3 && ui.SelectionVisible() && !ui.ProductionVisible(),
                    "Three-unit selection");
            for (auto& slot:ui.Groups().Slots())
                if (slot.control && slot.blueprint && slot.blueprint->mBlueprintId=="uul0002" && slot.count==2)
                    return slot.control->name;
            throw std::runtime_error("Engineer selection group");
        };
        auto group=mixed();
        auto* selectionSlot=ui.Find(group.c_str());
        Require(selectionSlot && ui.WheelToWorld(*selectionSlot),"Zoom above a selection portrait");
        for (const char* name:{"selectbar_unit2","selectbar_unit3","selectbar_unit4"}) {
            auto* portrait=ui.Find(name);
            Require(portrait!=nullptr,"Selection portrait");
            int x=int((portrait->rect.x0+portrait->rect.x1)*.5f);
            int y=int((portrait->rect.y0+portrait->rect.y1)*.5f);
            auto* target=ui.SelectionDoubleClick(ui.At(x,y),x,y);
            if (portrait->name=="selectbar_unit3")
                Require(target==portrait && target->selectionIndex==0,"Portrait double click uses its own row");
            else Require(!target,"Neighboring portraits have no double click");
        }
        // A double-click can still reach the third image when only two
        // groups remain. Verify the input path all the way to the client.
        {
            auto* icon=ui.Find("selectbar_unit3");
            auto point=MAKELPARAM(int((icon->rect.x0+icon->rect.x1)*.5f),
                                  int((icon->rect.y0+icon->rect.y1)*.5f));
            const auto count=ui.Groups().Slots()[0].count;
            host.Post(WM_LBUTTONDBLCLK,MK_LBUTTON,point);
            host.Post(WM_LBUTTONUP,0,point);
            host.Post(WM_CAPTURECHANGED);
            controls.Poll();
            Require(count && count<3 && s.view.selected.size()==count,
                    "Portrait double click selects the first group");
            group=mixed();
        }
        ReportGroup("box");
        for (unsigned id=0;id<3;++id) {
            auto p=s.receiver.FindUnit({id})->mPosition;
            std::printf("HUD group unit %u %.9g %.9g %.9g\n",id,p.x,p.y,p.z);
        }
        CheckScreenshot(".selection.png");
        PlayerAudio::CueCheck groupAudio("SC2/SC2/Interface/HUD/snd_UI_HUD_Generic_");
        PanelClick(group.c_str());
        Require(s.view.selected.size()==2 && s.driver.mSelection.Contains(1) &&
                s.driver.mSelection.Contains(2),"Select both engineers");
        ReportGroup("include");
        ModifiedKey(VK_CONTROL,'1');
        for (unsigned id:{1u,2u})
            Require(s.receiver.FindUnit({id})->HasSelectionSet("1"),"Create engineer control group");
        ReportGroup("assign");
        Render(true);
        group=mixed();
        PanelClick(group.c_str(),true);
        groupAudio.Selection();
        Render(true);
        Require(s.view.selected.size()==1 && s.driver.mSelection.Contains(0) &&
                !ui.SelectionVisible() && ui.ProductionVisible(),"Exclude engineers");
        ReportGroup("exclude");
        std::printf("Box selection 3 units 2 groups, selected 2 engineers then excluded them\n");
        ModifiedKey(VK_SHIFT,'1');
        Require(s.view.selected.size()==3 && s.driver.mSelection.Contains(0),"Append control group");
        ReportGroup("append");
        // Match the entire pose in groups_ui.lua. Earlier minimap and
        // panel exercises can leave the focus off the commander's center.
        stockskirmish::Script(s.L,
            "GetCamera('WorldCamera'):SnapTo(GetUnitById(0):GetPosition(),{math.pi,math.pi/2,0},60)");
        const auto start=v.controller.Focus();
        const auto origin=s.receiver.FindUnit({0})->mPosition;
        Require(start.x==origin.x && start.z==origin.z && v.controller.TargetDistance()==60.f,
                "Control group starting camera");
        // The stock Lua selection module uses wall time for its one-second
        // double tap. Give only that test a deterministic clock.
        auto clock=s.clock.seconds;
        s.clock.seconds=[] { return 80.; };
        Key('1');
        Require(s.view.selected.size()==2 && s.driver.mSelection.Contains(1) &&
                s.driver.mSelection.Contains(2),"Recall engineer control group");
        ReportGroup("recall");
        s.clock.seconds=[] { return 81.125; };
        Key('1');
        auto focus=v.controller.Focus();
        std::printf("HUD single %.9g %.9g %.9g %.9g\n",start.x,start.z,focus.x,focus.z);
        Require(focus.x==start.x && focus.z==start.z,"Expired group tap does not zoom");
        s.clock.seconds=[] { return 82.125; };
        Key('1');
        s.clock.seconds=clock;
        auto a=s.receiver.FindUnit({1})->mPosition,b=s.receiver.FindUnit({2})->mPosition;
        auto expected=(a+b)*.5f;
        auto range=40.f+std::max(std::fabs(b.x-a.x),std::fabs(b.z-a.z));
        focus=v.controller.Focus();
        std::printf("HUD group 1 focus %.3f %.3f range %.3f expected %.3f %.3f %.3f\n",
                    focus.x,focus.z,v.controller.TargetDistance(),expected.x,expected.z,range);
        Require(std::hypot(focus.x-expected.x,focus.z-expected.z)<.001f &&
                std::abs(v.controller.TargetDistance()-range)<.001f,"Group double tap camera bounds");
        ReportGroup("focus");
        Key(VK_OEM_COMMA);
        Require(s.view.selected.size()==1 && s.driver.mSelection.Contains(0),"Select commander by category");
        Require(!lua_gettop(s.L),"Control group stack balance");
        ReportGroup("commander");
        focus=v.controller.Focus();
        std::printf("HUD commander %.9g %.9g %.9g\n",focus.x,focus.z,v.controller.TargetDistance());
        std::puts("Stock Ctrl-1, Shift-1, 1 and Comma passed");
        Render(true);
    }
    void CheckOpening() {
        Require(!mission && !replay && !IsWindowVisible(host.window),"Opening test setup");
        auto& camera=v.controller;
        auto observe=[&] {
            auto focus=camera.Focus();
            std::printf("Skirmish camera %d %.6f %.6f %.6f %.6f %zu\n",s.sim.mTick,focus.x,focus.z,
                        camera.Distance(),camera.TargetDistance(),s.view.selected.size());
        };
        observe();
        Require(s.sim.mTick==0 && s.view.selected.empty() && camera.Distance()>100,
                "Initial map overview");
        CapturePanel(".overview.png");
        localClock.Start(s);
        // The menu fixture starts at speed +1. Camera motion uses real
        // seconds, but the script's selection delay uses simulation ticks.
        for (int i=1;i<=30;++i) {
            Update(.1);
            observe();
            if (i==5) CapturePanel(".zoom.png");
            else if (i<30) panels.UpdateHud(fraction,elapsed);
            if (s.sim.mTick<=10) Require(s.view.selected.empty(),"Selection before the camera delay");
            if (s.sim.mTick>=12) Require(s.driver.mSelection.Contains(0),"Stock opening selection");
        }
        Render(true,output);
        auto* acu=s.receiver.FindUnit({0});
        Require(acu && s.driver.mSelection.Contains(0) && panels.hud.ProductionVisible() &&
                std::abs(camera.Distance()-40.f)<.001f && std::abs(camera.Focus().x-acu->mPosition.x)<.01f &&
                std::abs(camera.Focus().z-acu->mPosition.z)<2.f && s.sim.mTick>=30,
                "Zoom to army avatar");
        // UI zoom frames the commander before projecting the camera onto
        // the map. An upright unit standing on a slope can differ from the
        // height sampled at its spawn point.
        Require(std::abs(camera.goal.y-acu->mPosition.y)<.001f,"Camera used the settled commander");
        CheckPivot();
    }
    void CheckPivot() {
        auto& camera=v.controller;
        auto& pending=s.input.mouse.rotated;
        const float limit=StrategicSettings::zoomLowerBound;
        const float north=camera.Yaw();
        Require(camera.Distance()<limit && camera.MaxDistance()>limit && !pending,
                "Opening view supports strategic zoom");
        auto turn=[&](int dx) {
            int x=int(width/2),y=int(height/2);
            host.Post(WM_MOUSEMOVE,0,MAKELPARAM(x,y));
            host.Post(WM_KEYDOWN,VK_SPACE);
            // First motion starts the turn. The next takes capture and
            // clears the pre-capture delta. Only then does the drag rotate.
            host.Post(WM_MOUSEMOVE,0,MAKELPARAM(x+1,y));
            host.Post(WM_MOUSEMOVE,0,MAKELPARAM(x+2,y));
            host.Post(WM_MOUSEMOVE,0,MAKELPARAM(x+2+dx,y+32));
            host.Post(WM_KEYUP,VK_SPACE);
            controls.Poll();
        };
        turn(140);
        const float heading=camera.Yaw(),pitch=camera.Pitch();
        Update(.016);
        Require(pending && !camera.resetting && camera.Yaw()==heading && camera.Pitch()==pitch &&
                std::abs(heading-north)>.1f,"Release Space below the strategic view");
        camera.SetTargetDistance(limit+40);
        camera.distance=std::nextafter(limit,0.f);
        controls.PrepareView();
        Require(pending && !camera.resetting,"Pivot follows displayed distance, not zoom target");
        camera.distance=limit;
        controls.PrepareView();
        Require(!pending && camera.resetting && camera.Yaw()==heading,"Pivot starts at the lower bound");
        Update(.016);
        Require(std::abs(camera.Yaw()-heading-.1f)<.00001f,"First smooth pivot step");
        for (int i=0;i<32 && camera.resetting;++i) Update(.016);
        Require(!camera.Rotated() && !camera.resetting && std::abs(camera.Yaw()-north)<.00001f,
                "Return to the map heading");
        turn(-140);
        Require(!pending && !camera.Rotated(),"No new pivot above the lower bound");
        camera.SetYaw(1.f);
        controls.PrepareView();
        Require(!camera.resetting,"Scripted yaw alone does not arm a viewport reset");
        camera.Reset();
        for (int i=0;i<32 && camera.resetting;++i) Update(.016);
        std::printf("Skirmish pivot release, threshold %.1f, smooth return and scripted view passed\n",limit);
    }
    void CheckResearch() {
        PlayerAudio::CueCheck audioCheck("SC2/SC2/Interface/Research/snd_UI_Research_");
        auto& tree=*panels.research;
        int tick=s.sim.mTick;
        PanelClick("b_research");
        auto points=tree.Available();
        Require(tree.Open() && tree.Group()=="LAND" && points>=5,"Research HUD open");
        std::printf("Research tree %u land nodes %u links %d points\n",
                    tree.Nodes(),tree.Links(),tree.Available());
        Require(tree.Nodes()>0 && tree.Links()>0,"Research node links");
        Require(!tree.At(10,200) && tree.At(width/2,height/2),"Research window bounds");
        CapturePanel(".research.png");
        PanelClick("btn_acu");
        Require(tree.Open() && s.driver.mSelection.Contains(0),"Use HUD outside research");
        Key(VK_ESCAPE);
        Require(tree.Open() && !s.driver.mSelection.Contains(0),"Clear selection outside research");
        PanelClick("btn_acu");
        Require(tree.Open() && s.driver.mSelection.Contains(0),"Restore selection with research open");
        for (auto* tab:{"rb_air","rb_naval","rb_structures","rb_commander","rb_land"}) {
            PanelClick(tab);
            Require(tree.Open() && tree.Nodes()>0,"Research tab");
            std::printf("Tab %s %u nodes\n",tree.Group().c_str(),tree.Nodes());
            Render(true);
            if (tree.Group()=="AIR") {
                PanelClick("menu");
                Require(tree.Open() && controls.paused && panels.hud.MenuVisible(),"Pause over research");
                CapturePanel(".research-menu.png");
                PanelClick("b_resume");
                Require(tree.Open() && !controls.paused && tree.Group()=="AIR" && s.sim.mTick==tick,
                        "Resume to the same research category");
            }
        }
        PanelClick("button_close");
        Require(!tree.Open(),"Close research by button");
        stockskirmish::Script(s.L,
            "local a=import('/lua/keymap/keymapper.lua').GetKeyMappings() "
            "assert(a.Tab.action=='ToggleResearchMenu') "
            "__savedResearchKeys={Tab=a.Tab,['Ctrl-J']=a['Ctrl-J']} "
            "IN_RemoveKeyMapTable({Tab=true,['Ctrl-J']=true}) "
            "IN_AddKeyMapTable({['Ctrl-J']=a.Tab})");
        Key(VK_TAB);
        Require(!tree.Open(),"Unbound research Tab");
        ModifiedKey(VK_CONTROL,'J');
        Require(tree.Open() && tree.Nodes()>0 && tree.Links()>0,"Remapped research opens");
        Key(VK_TAB);
        Require(tree.Open(),"Research ignores old binding");
        ModifiedKey(VK_CONTROL,'J');
        Require(!tree.Open(),"Remapped research closes");
        stockskirmish::Script(s.L,
            "IN_RemoveKeyMapTable({['Ctrl-J']=true}) "
            "IN_AddKeyMapTable(__savedResearchKeys) __savedResearchKeys=nil");
        std::printf("HUD research remap Ctrl-J opened and closed at tick %d\n",s.sim.mTick);
        Key(VK_TAB);
        Require(tree.Open() && tree.Group()=="LAND","Tab research shortcut");
        PanelClick("ULB_RADAR");
        Require(!tree.LastPurchase() && tree.Available()==points,"Locked item");
        host.Post(WM_MOUSEMOVE,0,ControlPoint("ULB_REGENERATION"));
        controls.Poll();
        CapturePanel(".research-tip.png");
        host.Post(WM_MOUSEMOVE,0,ControlPoint("ULB_REGENERATION"));
        controls.Poll();
        PanelClick("ULB_REGENERATION");
        Require(tree.LastPurchase() && tree.Available()==points-2,"Research regeneration cost");
        PanelClick("ULB_REGENERATION");
        Require(!tree.LastPurchase() && tree.Available()==points-2,"Duplicate item");
        PanelClick("ULB_RADAR");
        Require(tree.LastPurchase() && tree.Available()==points-3,"Predicted prerequisite and cost");
        host.Post(WM_MOUSEMOVE,0,MAKELPARAM(20,210));
        controls.Poll();
        // 0xbe4a1d reads the last published economy. The PC research window
        // subtracts pending charges before the next economy update arrives.
        Render(true);
        const auto& stored=panels.hud.Status().research;
        Require(stored==std::to_string(points),"Published balance before confirmation");
        int delay=0;
        for (int i=1;i<=24;++i) {
            Update(.1);
            if (!delay) {
                Render(true);
                if (stored==std::to_string(tree.Available())) delay=i;
            }
        }
        CapturePanel(".researched.png");
        Require(delay && tree.Available()==points-3 && stored==std::to_string(points-3),
                "Research balance reconciliation");
        std::printf("Research balance %d to %d, HUD caught up after %d ticks\n",
                    points,tree.Available(),delay);
        Key(VK_TAB);
        Require(!tree.Open() && !panels.hud.MenuVisible() && !host.quit && s.sim.mTick==tick+24,
                "Leave research safely");
        audioCheck.Research();
        stockskirmish::Script(s.L,
            "assert(IsCompletedResearch(GetResearchId('ULB_REGENERATION')) and "
            "IsCompletedResearch(GetResearchId('ULB_RADAR')) and GetResearchCosts()==0)");
        std::printf("HUD research confirmed regeneration and radar at tick %d\n",s.sim.mTick);
    }
    void CheckHunker() {
        PanelClick("btn_acu");
        FocusTestCommander();
        Render(true);
        auto& hud=panels.hud;
        auto* commander=s.receiver.FindUnit({0});
        auto* button=hud.Find("orders_abil_08");
        auto* clock=hud.Find("sb_orders_abil_08");
        auto* move=hud.Find("orders_move");
        Require(commander && s.driver.mSelection.Contains(0) && button && clock && move,
                "Commander ability controls");
        auto ability=[&]() -> const UnitAbilityInfo& {
            for (auto& item:commander->mUnitVariable.mAbilities)
                if (item.mBlueprint && item.mBlueprint->mBlueprintId=="acu_hunker") return item;
            throw std::runtime_error("Missing published Hunker record");
        };
        auto advance=[&](int ticks) {
            for (int i=0;i<ticks;++i) {
                Require(!s.sim.mStopped,"Game ended during ability test");
                Update(.1);
            }
            Render();
        };
        Require(!ability().mEnabled && button->visible && !button->enabled && !clock->visible &&
                button->style.textures[3]=="/textures/ui/common/icons/orders/pc_empty.dds",
                "Locked Hunker shows an empty slot");
        const auto& empty=button->rect;
        Require(panels.At((empty.x0+empty.x1)/2,(empty.y0+empty.y1)/2)==button,
                "Locked slot receives the rollover");
        auto& tree=*panels.research;
        PanelClick("b_research");
        PanelClick("rb_commander");
        ResearchPanel catalogue(s.L,s.orders);
        catalogue.Load();
        for (auto name:{"UCB_HEALTH","UCB_REGENERATION","UCA_HUNKER"}) {
            const auto id=catalogue.Id(name);
            const int price=catalogue.Cost(id);
            Require(price>0,"Missing commander research price");
            for (int n=0;n<70 && tree.Available()<price;++n) advance(50);
            const int before=tree.Available();
            Require(before>=price,"Commander research income");
            PanelClick(name);
            Require(tree.LastPurchase() && tree.Available()==before-price,"Commander research debit");
            std::printf("Commander research %s id %u cost %d balance %d to %d at tick %d\n",
                        name,unsigned(id),price,before,tree.Available(),s.sim.mTick);
            advance(20);
            Require(s.sim.mArmies.at(0)->ResearchFlag(id,2),"Commander research incomplete");
        }
        Key(VK_TAB);
        Render(true);
        Require(!tree.Open() && ability().mEnabled && button->visible && button->enabled &&
                button->style.textures[0]=="/textures/ui/common/icons/orders/pc_hunker_u.dds",
                "Hunker button after research");
        PanelClick("orders_abil_08",true);
        advance(4);
        Require(!ability().mActivated,"Right click started Hunker");
        auto pos=ControlPoint("orders_abil_08");
        Require(!host.UseWindowCapture(WM_LBUTTONDOWN,pos) &&
                !host.UseWindowCapture(WM_LBUTTONDBLCLK,pos),"Ability uses scene input");
        host.Post(WM_MOUSEMOVE,0,pos);
        controls.Poll();
        CapturePanel(".hunker.png");
        Require(hud.Find("label_order_tooltip")->visible &&
                hud.Find("label_order_tooltip")->style.text=="[K] Hunker","Hunker tooltip");
        Key('K');
        advance(12);
        Require(ability().mActivated && !button->enabled && !move->enabled &&
                hud.CommandsVisible(),"Active Hunker button lock");
        std::puts("HUD K activated Hunker from the ability keymap");
        int active=ability().mActivationTick;
        PanelClick("orders_abil_08");
        host.Post(WM_MOUSEMOVE,0,MAKELPARAM(20,210));
        controls.Poll();
        advance(24);
        Require(ability().mActivated && button->enabled && !move->enabled,"Hunker toggle delay");
        Require(!button->buttonPressed && button->buttonState==1,"Disabled exit kept Hunker hover");
        CapturePanel(".hunkered.png");
        // Hold until activation disables the slot, then release during the
        // cooldown. The command fired on press, not on the eventual release.
        host.Post(WM_MOUSEMOVE,0,pos);
        host.Post(WM_LBUTTONDOWN,MK_LBUTTON,pos);
        controls.Poll();
        advance(8);
        Require(panels.pressed==button && panels.soundHover==button->name,
                "A visible cooldown alone does not deliver mouse enter");
        host.Post(WM_MOUSEMOVE,MK_LBUTTON,pos);
        controls.Poll();
        Require(panels.pressed==button && panels.soundHover==clock->name,
                "Held motion at the same point enters the new cooldown");
        host.Post(WM_LBUTTONUP,0,pos);
        controls.Poll();
        Require(!panels.pressed && panels.soundHover==clock->name,"Release stays over the cooldown");
        Require(ability().mState==EAST_InCooldown && !button->enabled && move->enabled &&
                clock->visible && clock->style.color==0xffff0000u && clock->style.barDirection==5 &&
                clock->style.fill>0 && clock->style.fill<=1,"Hunker cooldown start");
        float before=clock->style.fill;
        advance(16);
        Require(clock->visible && clock->style.fill<before,"Hunker cooldown progress");
        host.Post(WM_MOUSEMOVE,0,MAKELPARAM(20,210));
        controls.Poll();
        CapturePanel(".cooldown.png");
        int cooldown=ability().mCooldownTick;
        host.Post(WM_MOUSEMOVE,0,pos);
        host.Post(WM_LBUTTONDOWN,MK_LBUTTON,pos);
        host.Post(WM_MOUSELEAVE);
        controls.Poll();
        Require(!panels.panelButtons && !panels.pressed && panels.soundHover.empty(),
                "Leaving the client drops a held ability");
        PanelClick("orders_abil_08");
        host.Post(WM_MOUSEMOVE,0,MAKELPARAM(20,210));
        controls.Poll();
        advance(48);
        Require(button->buttonPressed && button->buttonState==2,"Disabled release kept Hunker press");
        std::puts("Hunker retained hover and press across disabled input");
        Require(ability().mState==EAST_Ready && !ability().mActivated && !clock->visible &&
                button->enabled && move->enabled,"Hunker ready again");
        std::printf("HUD Hunker slot 8 active %d cooldown %d ready %d\n",active,cooldown,s.receiver.tick);
    }
    // Ctrl-K uses a different shipped action from the unmodified K ability.
    // Keep this on our hidden synthetic skirmish, and cancel before it expires.
    void CheckRangeControls(UserUnit& commander) {
        auto& ranges=panels.ranges;
        auto targets=[&](bool military,bool intel,bool strategic) {
            return GetUserOption(s.L,"allmilitary")==military &&
                   GetUserOption(s.L,"allintel")==intel &&
                   GetUserOption(s.L,"strategic_overlay")==strategic &&
                   ranges.strategic.Requested()==strategic;
        };
        const auto origin=v.controller.Focus();
        const float distance=v.controller.Distance();
        const auto tick=s.sim.mTick;
        const auto icons=panels.map.IconCount();
        auto pointAt=[&](const gpg::Vector3& position) {
            auto p=s.camera.Project(position);
            host.Post(WM_MOUSEMOVE,0,MAKELPARAM(std::lround(p.x),std::lround(p.y)));
            controls.Poll();
            Update(0);
            Require(s.cursorState.current.target.Get()==&commander,"Range hover target");
        };
        Require(targets(false,false,true) && ranges.renderer.filters.size()==6 &&
                !ranges.renderer.pass && fog.Enabled(),"Initial PC range filters");
        pointAt(commander.mPosition);
        ModifiedKey(VK_CONTROL,'W');
        CapturePanel(".weapon-range.png");
        auto weapons=ranges.renderer.pass;
        Require(targets(true,false,true) && weapons==2,"Selected and hovered weapon passes");
        ReportIndicators(5);
        v.Focus(origin.x,origin.z,200);
        pointAt(commander.mPosition);
        ModifiedKey(VK_CONTROL,'I');
        terrainframe::Snapshot both,clear;
        CapturePanel(".intel-range.png",&both);
        auto combined=ranges.renderer.pass;
        Require(targets(true,true,true) && combined>=4,"Weapon and radar passes");
        ReportIndicators(6);
        const auto menuButton=ControlPoint("menu");
        Require(draw::SceneRenderSettings::ui && !s.frameServices.uiHidden,"Visible PC interface");
        ModifiedKey(VK_CONTROL,'U');
        CapturePanel(".interface-off.png");
        Require(!draw::SceneRenderSettings::ui && !s.frameServices.uiHidden && !worldIcons &&
                !worldResources && !ranges.renderer.pass && targets(true,true,true) &&
                ControlPoint("menu")==menuButton && s.driver.mSelection.Contains(commander.mId.value),
                "Ctrl-U hides the interface while retaining its controls");
        ReportIndicators(7);
        ModifiedKey(VK_CONTROL,'U');
        CapturePanel(".interface-on.png");
        Require(draw::SceneRenderSettings::ui && ranges.renderer.pass==combined &&
                targets(true,true,true) && ControlPoint("menu")==menuButton &&
                s.sim.mTick==tick && !lua_gettop(s.L),"Ctrl-U restores overlays without advancing");
        ReportIndicators(8);
        std::printf("HUD Ctrl-U hidden then restored %u range layers tick %d\n",unsigned(combined),tick);
        ModifiedKey(VK_CONTROL,'W');
        Render();
        Require(targets(false,true,true) && ranges.renderer.pass>=2,"Radar without weapons");
        ReportIndicators(9);
        ModifiedKey(VK_CONTROL,'I');
        CapturePanel(".ranges-off.png",&clear);
        // Compare the same terrain at the same tick. Check the original
        // commander radii on screen as well as the submitted draw passes.
        auto difference=[&](float radius) {
            auto world=commander.mPosition;
            world.x+=radius;
            world.y=s.sim.mMap->SurfaceHeight(world.x,world.z);
            auto pt=s.camera.Project(world);
            int x=int(std::lround(pt.x)),y=int(std::lround(pt.y));
            Require(x>=2 && y>=2 && x+2<int(width) && y+2<int(height),"Range sample outside viewport");
            auto redMinusBlue=[](unsigned rgb) { return int((rgb>>16)&255)-int(rgb&255); };
            int total=0;
            for (int j=y-2;j<=y+2;++j) for (int i=x-2;i<=x+2;++i) {
                const auto index=width*j+i;
                total+=redMinusBlue(both.at(index))-redMinusBlue(clear.at(index));
            }
            return total/25;
        };
        int weapon=difference(20),gap=difference(40),radar=difference(60);
        std::printf("HUD projected ranges red %d gap %d blue %d\n",weapon,gap,-radar);
        Require(weapon>15 && std::abs(gap)<5 && radar<-15,"Projected weapon and radar colors");
        Require(targets(false,false,true) && ranges.renderer.pass==0 && fog.Enabled() &&
                panels.map.IconCount()==icons,"Clear ranges and preserve fog and minimap");
        ReportIndicators(10);
        ModifiedKey(VK_CONTROL,'O');
        Require(targets(false,false,false),"Disable strategic overlay");
        ReportIndicators(11);
        ModifiedKey(VK_CONTROL,'O');
        v.Focus(origin.x,origin.z,distance);
        pointAt(commander.mPosition);
        Render();
        Require(targets(false,false,true) && !ranges.renderer.pass && !lua_gettop(s.L) &&
                s.sim.mTick==tick && s.driver.mSelection.Contains(commander.mId.value),
                "Restore range controls");
        ReportIndicators(12);
        std::printf("HUD Ctrl-W layers %u Ctrl-I combined %u cleared 0 Ctrl-O restored tick %d\n",
                    unsigned(weapons),unsigned(combined),tick);
    }
    void ReportIndicators(int step) {
        std::printf("HUD indicators %d %d %d %d %d %d %d\n",step,int(draw::defaultLifeBars.enabled),
                    int(draw::defaultStrategicIcons.always),int(draw::SceneRenderSettings::ui),
                    int(GetUserOption(s.L,"allmilitary")),int(GetUserOption(s.L,"allintel")),
                    int(GetUserOption(s.L,"strategic_overlay")));
    }
    void CheckWorldIndicators() {
        const auto bars=hud.barCount;
        const auto icons=worldIcons;
        Require(bars==3 && s.receiver.localArmy==0 && draw::defaultLifeBars.enabled &&
                !draw::defaultStrategicIcons.always && GetUserOption(s.L,"show_attached_unit_lifebars"),
                "Initial unit indicators");
        ReportIndicators(0);
        auto altL=[&] {
            host.Post(WM_SYSKEYDOWN,VK_MENU);
            host.Post(WM_SYSKEYDOWN,'L',1L<<29);
            host.Post(WM_SYSKEYUP,'L',1L<<29);
            host.Post(WM_SYSKEYUP,VK_MENU);
            controls.Poll();
        };
        altL();
        Render();
        Require(!draw::defaultLifeBars.enabled && !hud.barCount && !controls.keys[VK_MENU],
                "Alt-L hides health bars");
        ReportIndicators(1);
        altL();
        ReportIndicators(2);
        ModifiedKey(VK_CONTROL,'Y');
        Render();
        auto shown=worldIcons;
        Require(draw::defaultLifeBars.enabled && hud.barCount==bars &&
                draw::defaultStrategicIcons.always && shown>icons,"Ctrl-Y shows close strategic icons");
        ReportIndicators(3);
        CapturePanel(".close-icons.png");
        ModifiedKey(VK_CONTROL,'Y');
        Render();
        Require(!draw::defaultStrategicIcons.always && worldIcons==icons && hud.barCount==bars &&
                s.driver.mSelection.Contains(0) && s.sim.mTick==10 && !lua_gettop(s.L),
                "Restore close indicators");
        ReportIndicators(4);
        std::printf("HUD Alt-L bars %u to 0 to %u, Ctrl-Y close icons %u to %u to %u\n",
                    bars,hud.barCount,icons,shown,worldIcons);
    }
    void CheckHudTips() {
        auto& info=panels.info;
        auto point=[&](LPARAM pos,float seconds) {
            host.Post(WM_MOUSEMOVE,0,pos);
            controls.Poll();
            Update(seconds);
            Render();
        };
        auto research=ControlPoint("b_research");
        point(research,.5f);
        Require(!info.TipVisible(),"Delay before research tooltip");
        point(research,.25f);
        auto* label=info.Find("ttip_simple_label");
        Require(info.TipVisible() && label && label->style.text=="Access Research",
                "Localized research tooltip");
        Update(0);
        CapturePanel(".hud-tip.png");
        auto commander=ControlPoint("btn_acu");
        point(commander,.25f);
        Require(!info.TipVisible(),"Changing tooltip owner");
        point(commander,.5f);
        Require(info.TipVisible() && label->style.text=="Select Your ACU","Commander tooltip");
        point(MAKELPARAM(width/2,height/2),0);
        Require(!info.TipVisible(),"Leave PC tooltip");
        std::puts("HUD tooltips research and commander after 0.75 seconds");
    }
    void CheckPings() {
        auto& pings=panels.pings;
        Require(exercise && !IsWindowVisible(host.window) && !mission && !replay &&
                pings.frame && !pings.Active() && !panels.Modal(),"Hidden tactical ping setup");
        auto mark=[&](int x,int key,const char* kind,const char* color) {
            host.Post(WM_MOUSEMOVE,0,MAKELPARAM(x,height/2));
            controls.Poll();
            Update(0);
            Require(!panels.Over() && s.cursorState.current.valid,"Tactical ping terrain");
            Key(key);
            for (int i=0;i<3;++i) Update(.1);
            Render();
            Require(pings.Active() && !pings.Captured(),"Tactical ping controls");
            std::string test=R"lua(
                local item=assert(playerSync.ping and playerSync.ping[1])
                assert(item.Owner==GetFocusArmy()-1 and item.Lifetime==6)
            )lua";
            test+=" assert(item.Type=='"+std::string(kind)+"' and item.ArrowColor=='"+color+"')";
            stockskirmish::Script(s.L,test.c_str());
        };
        auto focus=v.controller.Focus();
        v.Focus(focus.x,focus.z,180);
        mark(width/2-235,VK_F5,"alert","yellow");
        for (int i=0;i<10;++i) Update(.1);
        mark(width/2,VK_F6,"move","blue");
        CapturePanel(".ping-move.png");
        for (int i=0;i<10;++i) Update(.1);
        mark(width/2+235,VK_F7,"attack","red");
        CapturePanel(".pings.png");
        v.Focus(focus.x,focus.z,v.controller.MaxDistance());
        for (int i=0;i<3;++i) Update(.1);
        Require(pings.Active() && v.controller.TargetDistance()>.4f*v.controller.MaxDistance(),"Pings before strategic zoom");
        CapturePanel(".ping-rings.png");
        auto visibleRing=[&](const char* color) {
            std::string name=std::string("ring_")+color+"02-blur.dds";
            for (auto* child:pings.view->mChildren) {
                auto* ring=dynamic_cast<CMauiBitmap*>(child);
                if (!ring || ring->IsHidden() || !ring->IsHitTestDisabled() ||
                    ring->mAlpha<=0 || ring->mAlpha>=1 || ring->mWidth.Get()<=0 ||
                    ring->mWidth.Get()!=ring->mHeight.Get()) continue;
                for (const auto& texture:ring->mTextures) {
                    auto* file=dynamic_cast<CD3DFileBatchTexture*>(texture.batch.get());
                    if (file && file->data && file->Name().find(name)!=std::string::npos)
                        return ring->mLeft.Get()+.5f*ring->mWidth.Get();
                }
            }
            return -1.f;
        };
        auto yellow=visibleRing("yellow"),blue=visibleRing("blue"),red=visibleRing("red");
        Require(0<yellow && yellow<blue && blue<red && red<width,"Three distinct tactical rings");
        std::puts("HUD strategic rings yellow, blue and red from left to right");
        FocusTestCommander();
        for (int i=0;i<80 && pings.Active();++i) Update(.1);
        Require(!pings.Active() && !pings.Captured() && !panels.unitText.Active() &&
                s.driver.mSelection.Contains(0),"Tactical ping lifetime");
        std::printf("HUD F5 alert yellow, F6 move blue, F7 attack red cleared at tick %d\n",s.sim.mTick);
    }
    void CheckCountdown() {
        auto& text=panels.unitText;
        auto* commander=s.receiver.FindUnit({0});
        Require(exercise && !IsWindowVisible(host.window) && !mission && !replay &&
                commander && s.driver.mSelection.Contains(0) && s.orders.Selected().size()==1 &&
                text.frame && !text.Active(),"Hidden countdown start");
        auto find=[&]() -> CMauiText* {
            for (auto* item:text.frame->mChildren) {
                if (item->mRenderPass!=text.pass) continue;
                if (auto* label=dynamic_cast<CMauiText*>(item)) return label;
            }
            return nullptr;
        };
        auto expect=[&](const char* value,int count) {
            for (int n=0;n<count;++n) {
                Update(.1);
                Render();
                auto* label=find();
                if (label && label->GetText()==value) return label;
            }
            throw std::runtime_error(std::string("Missing Ctrl-K caption ")+value);
        };
        ModifiedKey(VK_CONTROL,'K');
        auto* first=expect("5",5);
        auto where=s.camera.Project(commander->mPosition);
        Require(first->mAlpha>0 && first->mDropShadow && first->IsHitTestDisabled() &&
                std::abs(first->mLeft.Get()+.5f*first->mWidth.Get()-where.x)<.05f &&
                std::abs(first->mTop.Get()+50.f-where.y)<.05f &&
                where.y>65 && where.y<float(height) && where.x>0 && where.x<float(width),
                "Ctrl-K projected countdown");
        auto initial=s.sim.mTick;
        CapturePanel(".countdown.png");
        expect("4",14);
        ModifiedKey(VK_CONTROL,'K');
        expect("Cancelled",5);
        CapturePanel(".cancelled.png");
        for (int i=0;i<12;++i) { Update(.1);Render(); }
        Require(!text.Active() && !panels.Modal() && s.driver.mSelection.Contains(0) &&
                s.receiver.FindUnit({0})==commander && !commander->mDead,
                "Dismissed countdown");
        stockskirmish::Script(s.sim.mLua,
            "assert(GetEntityById(0) and not GetEntityById(0).SelfDestructThread)");
        std::printf("HUD Ctrl-K countdown 5 tick %d then 4 and Cancelled tick %d\n",initial,s.sim.mTick);
    }
    void CheckClock() {
        Require(exercise && !IsWindowVisible(host.window) && results && s.sim.mTick==10,
                "Hidden local clock setup");
        Require(LocalClock::Lead(0,500)==5 && LocalClock::Lead(0,100)==1 &&
                LocalClock::Lead(1,500)==6 && LocalClock::Lead(4,500)==12 &&
                LocalClock::Lead(0,0)==0 && LocalClock::Lead(0,5000)==20,
                "Local speed and lag limits");
        localClock.Start(s);
        auto* client=s.client.clients.LocalClient();
        Require(client!=nullptr,"Clock needs a local command source");
        const auto tick=s.sim.mTick;
        const auto start=s.client.beat;
        const auto lead=s.client.queued;
        Require(lead==6 && client->QueuedBeat()==start+lead,"Local queue setup");
        Key(VK_F10);
        const double seconds=.10001/double(GameSpeedMultiplier(s.client.clients.EffectiveGameSpeed()));
        for (unsigned i=1;i<=lead;++i) {
            Update(seconds);
            Require(s.sim.mTick==tick+int(i) && s.sim.mPausedBy==-1 &&
                    s.client.beat==start+i && s.client.queued==lead,"Pending local pause");
        }
        Update(seconds);
        const auto paused=s.client.beat;
        Require(controls.paused && panels.hud.MenuVisible() && s.sim.mPausedBy==0 &&
                s.sim.mTick==tick+int(lead) && !s.client.queued &&
                client->QueuedBeat()==paused,"Delayed pause and queued beat drain");
        CapturePanel(".paused.png");
        Key(VK_F10);
        Update(.25);
        Require(!controls.paused && !panels.hud.MenuVisible() && s.sim.mPausedBy==0 &&
                s.client.beat==paused,"Pause command deadline");
        Update(.001);
        Require(s.sim.mPausedBy==-1 && s.sim.mTick==tick+int(lead)+1 && s.client.queued==lead &&
                s.client.beat==paused+1 && client->QueuedBeat()==s.client.beat+lead,
                "Delayed resume and queue refill");
        CapturePanel(".resumed.png");
        std::printf("Local clock pause tick %d resumed %d lead %u\n",tick+int(lead),s.sim.mTick,lead);
        host.quit=true;
    }
    void CheckOutcome(bool won) {
        Require(exercise && !IsWindowVisible(host.window) && results && s.sim.mTick==10,
                "Hidden skirmish outcome setup");
        const int speed=s.client.clients.EffectiveGameSpeed();
        localClock.Start(s);
        std::printf("Outcome speed %d lag %.0f lead %u\n",speed,double(SimDriverConsole::Lag),s.client.queued);
        for (const auto& side:launch.match.sides)
            std::printf("Outcome seat %s %d %d %u %s\n",side.army.c_str(),side.faction,side.team,
                        side.color,side.personality.empty()?"local":side.personality.c_str());
        if (!won) {
            Key(VK_OEM_COMMA);
            auto& text=panels.unitText;
            Require(text.frame && !text.Active() && s.driver.mSelection.Contains(0),"Select commander");
            bool five=false,four=false,cancelled=false;
            const auto seconds=.10001/double(GameSpeedMultiplier(speed));
            while (s.sim.mTick<175 && !s.sim.mStopped && results->notices.lastMusic.empty()) {
                int t=s.sim.mTick;
                if (t==20 || t==34 || t==48) {
                    std::printf("Outcome Ctrl-K %d\n",t);
                    ModifiedKey(VK_CONTROL,'K');
                }
                Update(seconds);
                Require(s.sim.mTick==t+1,"Step one running tick");
                if (t>58) continue;
                Render();
                for (auto* item:text.frame->mChildren) {
                    if (item->mRenderPass!=text.pass) continue;
                    auto* label=dynamic_cast<CMauiText*>(item);
                    if (!label || label->mHidden) continue;
                    if (label->GetText()=="5" && !five) {
                        five=true;
                        CapturePanel(".countdown.png");
                    }
                    if (label->GetText()=="4" && five) four=true;
                    if (label->GetText()=="Cancelled" && four && !cancelled) {
                        cancelled=true;
                        CapturePanel(".cancelled.png");
                    }
                }
            }
            Require(five && four && cancelled,"Visible self-destruct countdown and cancellation");
        }
        while (s.sim.mTick<200 && !s.sim.mStopped && results->notices.lastMusic.empty()) Beat();
        int first=s.sim.mTick;
        auto* sim=s.sim.mLua;
        lua_getglobal(sim,"outcomeDead");
        int dead=int(lua_tonumber(sim,-1));
        lua_pop(sim,1);
        std::printf("Outcome dead %d army %d\n",dead,won?2:1);
        Require(dead>0 && first>=dead,"Commander death and notice order");
        if (!won) {
            lua_getglobal(sim,"outcomeChanges");
            int previous=0;
            for (int n=1;n<=3;++n) {
                lua_rawgeti(sim,-1,n);
                int changed=int(lua_tonumber(sim,-1));
                lua_pop(sim,1);
                std::printf("Outcome armed %d %d\n",changed,n%2);
                Require(changed>previous,"Missing self-destruct transition");
                previous=changed;
            }
            lua_pop(sim,1);
            Require(dead-previous==50,"Completed Ctrl-K countdown");
        }
        auto cue=std::string("SC2/MUSIC/MP/")+(won?"Win":"Lose");
        Require(!s.sim.mStopped && !ShowingResults() && results->notices.lastMusic==cue,
                "Skirmish notice precedes summary");
        auto& layers=panels.production.layers;
        unsigned labels=0;
        // The projected last second of Ctrl-K can still be fading on the
        // separate unit-text pass when the result messages first arrive.
        for (auto* child:layers.frame->mChildren)
            if (auto* text=dynamic_cast<CMauiText*>(child);
                    text && !text->mHidden && child->mRenderPass!=panels.unitText.pass) {
                ++labels;
                std::printf("Result label %s\n",text->GetText().c_str());
            }
        Require(labels==2,"Skirmish result labels");
        Update(0);
        CapturePanel(".notice.png");
        while (!s.sim.mStopped && s.sim.mTick-first<250) {
            Beat();
            if (!ShowingResults()) layers.frame->OnFrame(.1f);
        }
        Require(!panels.unitText.Active(),"Countdown label expired before summary");
        Require(s.sim.mStopped && s.receiver.stopped && s.sim.mTick-first>=150 &&
                ShowingResults(),"Final skirmish beat");
        // The result script switches to observer. The rating bit (0xca6f82,
        // 0x9b9480) now describes the empty focus, not the player's row.
        const auto& summary=results->view.Summary();
        Require(s.receiver.FocusArmy()==~0u && s.receiver.localArmy==~0u &&
                s.view.selected.empty() && !summary.localWon,"Postgame spectator focus");
        Require(summary.populated && summary.players.size()==2 &&
                summary.winners.size()==1 && summary.losers.size()==1 &&
                summary.winners.front()==&summary.byArmy.at(won?0:1) &&
                summary.losers.front()==&summary.byArmy.at(won?1:0),"Final winning and defeated armies");
        stockskirmish::Script(s.L,won?"assert(SessionGetScenarioInfo().MapVictory==true)":
                                        "assert(SessionGetScenarioInfo().MapVictory==false)");
        std::printf("Skirmish notices %d end %d cue %s\n",first,s.sim.mTick,cue.c_str());
        CheckResults(false);
        Require(panels.files.change.kind==SessionChange::Kind::Lobby && !lua_gettop(s.L) &&
                !lua_gettop(s.sim.mLua),"Result menu exit and stack balance");
        host.quit=true;
    }

    // The title test enters through the same pause confirmation as a
    // normal player, then drives the summary and its replay name editor.
    void CheckResults(bool saving=true,bool loaded=false) {
        Require(results && results->Visible(),"Missing skirmish result");
        auto& view=results->view;
        auto click=[&](const char* key) {
            auto* target=view.Find(key);
            if (!target || !target->visible || !target->enabled)
                throw std::runtime_error(std::string("Missing result button ")+key);
            int x=(target->rect.x0+target->rect.x1)/2,y=(target->rect.y0+target->rect.y1)/2;
            auto* hit=view.Current()->Pick(x,y,false);
            while (hit && hit!=target) hit=static_cast<ui::Element*>(hit->parent);
            Require(hit==target,"Blocked result button");
            auto pos=MAKELPARAM(x,y);
            host.Post(WM_MOUSEMOVE,0,pos);
            host.Post(WM_LBUTTONDOWN,MK_LBUTTON,pos);
            host.Post(WM_LBUTTONUP,0,pos);
            controls.Poll();
            view.Update();
        };
        auto tick=s.sim.mTick;
        // Inspect the snapshot immediately on resignation. A natural end
        // has already stopped and must remain unchanged after a frame.
        Update(results->Finishing()?0:.2);
        Require(s.sim.mTick==tick && view.Summary().populated && view.Summary().players.size()==2 &&
                view.Summary().scores.size()==2 && view.Find("btn_quit"),"Summary score snapshot");
        CapturePanel(loaded?".loaded.summary.png":".summary.png");
        if (height>=768) for (auto* key:{"btn_quit","btn_savereplay"}) {
            auto* control=view.Find(key);
            Require(control && control->rect.y0>=0 && control->rect.y1<=int(height) &&
                    control->rect.x0>=0 && control->rect.x1<=int(width),"Summary button outside viewport");
        }
        auto* tag=view.Find("label_gamertag");
        Require(tag && !tag->style.text.empty() && tag->style.text!="GamerTag" &&
                tag->style.text==view.ActiveManager().LocalPlayer().mUnknown40,"Local player summary label");
        for (const auto* tab:{"units","resources","research","summary"}) {
            click((std::string("rb_")+tab).c_str());
            auto* group=view.Find((std::string("g_")+tab).c_str());
            Require(group && group->visible,"Wrong results tab");
            if (std::string(tab)=="units") CapturePanel(loaded?".loaded.statistics.png":".statistics.png");
        }
        if (saving) {
            click("btn_savereplay");
            auto* edit=view.Find("edit_name");
            Require(edit && edit->visible,"Replay name edit");
            auto name="MenuCopy_"+std::to_string(GetCurrentProcessId());
            for (char c:name) host.Post(WM_CHAR,c,0);
            controls.Poll();
            Require(edit->style.text==name,"Typed replay name");
            CapturePanel(".savereplay.png");
            click("b_01");
            auto suffix=checkPack.enabled?".SC2ReplayDLC":".SC2Replay";
            Require(view.LastSaved()==name+suffix && view.Find("btn_quit"),"Save replay from results");
            LocalReplay replayCopy;
            Require(replayCopy.Open(view.LastSaved()) && replayCopy.beats==s.client.beat,
                    "Manual replay stream");
            click("btn_savereplay");
            edit=view.Find("edit_name");
            Require(edit && edit->visible,"Reopen Save Replay");
            if (edit->style.text.empty()) {
                for (char c:name) host.Post(WM_CHAR,c,0);
                controls.Poll();
            }
            Require(edit->style.text==name,"Re-enter isolated replay name");
            click("b_01");
            CapturePanel(".replace_replay.png");
            click("b_2_2");
            Require(view.Find("edit_name") && view.Find("edit_name")->style.text==name,
                    "Cancel replay overwrite");
            click("b_01");
            click("b_1_2");
            LocalReplay replaced;
            Require(view.Find("btn_quit") && replaced.Open(view.LastSaved()) &&
                    replaced.beats==replayCopy.beats && replaced.commands==replayCopy.commands,
                    "Replaced replay stream");
            std::puts("Replay overwrite cancelled then confirmed");
            std::printf("Menu results players %zu saved %s beats %u\n",view.Summary().players.size(),
                        view.LastSaved().c_str(),replayCopy.beats);
        } else {
            auto* save=view.Find("btn_savereplay");
            Require(save && !save->enabled,"Save Replay requires a recording");
        }
        // The fresh path saves the replay immediately. Here we stay on the
        // restored match's summary long enough for the normal result sync.
        if (loaded) {
            auto* clock=view.Find("label_matchtime");
            Require(results->Finishing() && clock && !clock->style.text.empty() &&
                    !panels.hud.MenuVisible(),"Missing resignation snapshot");
            const auto time=clock->style.text;
            for (int n=0;n<100 && results->Finishing();++n) Update(.10001);
            Require(results->notices.lastMusic=="SC2/MUSIC/MP/Lose" && s.sim.mTick>tick &&
                    view.Visible() && view.Find("label_matchtime")==clock && clock->style.text==time,
                    "Resignation must deliver result audio behind a fixed summary");
            tick=s.sim.mTick;
            Update(.4);
            Require(s.sim.mTick==tick,"World advanced beyond the local result");
        }
        click("btn_quit");
        Require(!view.Visible() && s.sim.mTick==tick && view.Change(panels.files.change),
                "Close summary without advancing world");
    }

    void CheckReplay(const stockreplay::Playback& stream) {
        Require(replay && !IsWindowVisible(host.window) && s.launch.replay &&
                s.db.mSource==255 && s.receiver.FocusArmy()==~0u,"Hidden replay observer");
        auto& watch=replay->watch;
        auto& bar=watch.hud;
        auto click=[&](const char* name,bool cancel=false) {
            auto* control=bar.Find(name);
            Require(control && control->visible && control->enabled,"Replay button");
            auto r=control->rect;
            int x=(r.x0+r.x1)/2,y=(r.y0+r.y1)/2;
            Require(bar.Pick(x,y)==control,"Replay button hit");
            auto point=MAKELPARAM(x,y);
            auto release=cancel?MAKELPARAM(width/2,height/2):point;
            host.Post(WM_MOUSEMOVE,0,point);
            host.Post(WM_LBUTTONDOWN,MK_LBUTTON,point);
            host.Post(WM_MOUSEMOVE,MK_LBUTTON,release);
            host.Post(WM_LBUTTONUP,0,release);
            host.Post(WM_CAPTURECHANGED);
            controls.Poll();
            Require(!watch.Pressed() && !s.input.mouse.captured,"Replay pointer released");
        };
        auto checkObserver=[&] {
            auto& game=panels.hud;
            Require(!game.TopVisible() && !game.MapVisible(),"Observer top scene");
            for (auto* key:{"menu","map_image","b_minimap"}) {
                auto* item=game.Find(key);
                Require(item!=nullptr,key);
                auto r=item->rect;
                Require(game.At((r.x0+r.x1)/2,(r.y0+r.y1)/2)!=item,"Hidden observer control");
            }
        };
        auto finish=[&] {
            CapturePanel(".finished.png");
            click("b_end_lit");
            Require(watch.ReturnToTitle() && panels.files.change.kind==SessionChange::Kind::Lobby &&
                    !host.quit && !lua_gettop(s.L) && !lua_gettop(s.sim.mLua),"Replay exit to title");
            std::printf("Replay player tick %d speed %d focus %u observer %u\n",s.sim.mTick,watch.Speed(),
                        s.receiver.FocusArmy(),s.db.mSource);
            v.library.Verify();
        };
        Update(0);
        checkObserver();
        if (s.client.replayBeats<=10) {
            Update(.25);
            Require(watch.Finished() && !watch.ReturnToTitle() && s.client.AtReplayEnd() &&
                    s.sim.mTick==int(s.client.replayBeats)+1 && s.client.publishedStop && s.receiver.stopped &&
                    bar.Find("b_end_lit")->visible &&
                    !bar.Find("b_speed_plus")->enabled,"Hold early replay at its final beat");
            finish();
            return;
        }
        Require(s.sim.mTick==10 && bar.Find("label_clock")->style.text=="00:00:01" &&
                !watch.Paused() && !watch.Finished(),"Initial replay clock");
        CapturePanel(".observer.png");
        stockskirmish::Script(s.L,R"lua(
            assert(type(UIShowKeyBindings)=='function' and type(UIToggleScoreboard)=='function')
            assert(select('#',UIToggleScoreboard())==0)
        )lua");
        Key(VK_F2);
        Require(!panels.scores.Board() && !panels.scores.Visible() && !panels.scores.ChatActive() &&
                !panels.Modal() && !controls.paused,"No match scoreboard for observers");
        Key(VK_F1);
        Update(0);
        Require(panels.options.Visible() && panels.options.Find("scrollbar_down") &&
                !panels.options.Find("btn_controls") && !controls.keys[VK_F1] &&
                !controls.paused && !watch.Paused() && s.sim.mTick==10,"Observer key bindings");
        Key(VK_ESCAPE);
        Require(panels.options.StandaloneBindings(),"Escape keeps observer bindings");
        PanelClick("b_ok");
        Require(!panels.Modal() && !host.quit && !watch.Paused(),"Dismiss observer bindings");
        Key(VK_F10);
        Require(panels.hud.MenuVisible() && controls.paused && watch.Paused() &&
                s.input.pause.depth==1 && !bar.Paused(),"Observer pause menu");
        for (auto* name:{"b_save","b_load","b_restart"}) {
            auto* item=panels.hud.Find(name);
            Require(item && !item->enabled,"Replay file actions disabled");
        }
        for (auto* name:{"t_save","t_load","t_restart"}) {
            auto* label=panels.hud.Find(name);
            Require(label && label->style.color==0xffffffffu,"Replay pause menu preserves white labels");
        }
        click("b_speed_plus");
        Require(panels.hud.MenuVisible() && watch.Paused() && watch.Speed()==1 &&
                s.input.pause.depth==1,"Replay controls above the pause menu");
        click("b_speed_minus");
        Require(watch.Speed()==0 && s.sim.mTick==10,"Speed changes do not advance a held replay");
        Key(VK_F10);
        Require(!panels.Modal() && !controls.paused && !watch.Paused() &&
                s.input.pause.depth==0,"Return to observer");
        Key(VK_F10);
        Require(panels.hud.MenuVisible() && controls.paused && watch.Paused() &&
                s.input.pause.depth==1,"Observer menu reopened");
        Key(VK_ESCAPE);
        Require(panels.hud.MenuVisible() && watch.Paused(),"Escape preserves observer menu");
        Key(VK_F10);
        Require(!panels.Modal() && !controls.paused && !watch.Paused() && !host.quit &&
                !s.input.pause.depth,"F10 dismisses observer menu");
        Key(VK_TAB);
        Require(!panels.Modal() && !watch.Paused(),"Observer research shortcut");
        stockskirmish::Script(s.L,R"lua(
            local map=import('/lua/keymap/keymapper.lua').GetKeyMappings()
            IN_AddKeyMapTable({['Ctrl-F9']=map.F10,F10=map.Pause,F9=map.Tab,
                               Tab=map.Pause,['Ctrl-Tab']=map.NumPlus,['Shift-F9']=map.NumMinus})
        )lua");
        Key(VK_F9);
        Key(VK_TAB);
        ModifiedKey(VK_CONTROL,VK_TAB);
        Update(0);
        Require(watch.Paused() && bar.Paused() && watch.Speed()==1 && bar.DisplayedSpeed()==1 &&
                s.input.pause.depth==1 && !panels.Modal(),"Observer Tab and Ctrl-Tab");
        host.Post(WM_KEYDOWN,VK_SHIFT);
        host.Post(WM_KEYDOWN,VK_F9);
        host.Post(WM_KEYUP,VK_SHIFT);
        host.Post(WM_KEYUP,VK_F9);
        controls.Poll();
        Key(VK_TAB);
        Update(0);
        Require(!watch.Paused() && !bar.Paused() && !watch.Speed() && !s.input.pause.depth &&
                !controls.keys[VK_F9] && !controls.keys[VK_SHIFT] && s.sim.mTick==10 &&
                !lua_gettop(s.L),"Observer Shift-F9 release and resume");
        std::puts("Replay remapped Tab pause, Ctrl-Tab and Shift-F9 rate controls passed");
        ModifiedKey(VK_CONTROL,VK_F9);
        Require(panels.hud.MenuVisible() && controls.paused && watch.Paused(),"Modified observer menu");
        Key(VK_F10);
        Require(panels.hud.MenuVisible() && s.input.pause.depth==1 && !bar.Paused(),
                "Ignore reassigned pause behind the menu");
        ModifiedKey(VK_CONTROL,VK_F9);
        Require(!panels.Modal() && !controls.paused && !watch.Paused() && !s.input.pause.depth,
                "Close with the assigned observer menu key");
        UIKeyMap::Get().Clear();
        UIKeyMap::Get().Load(s.L);
        click("b_pause",true);
        Require(!watch.Paused(),"Replay cancelled click");
        click("b_pause");
        Update(.25);
        Require(watch.Paused() && s.sim.mTick==10 && bar.Find("b_play")->visible,"Replay paused");
        CapturePanel(".held.png");
        click("b_speed_plus");
        Require(watch.Speed()==1,"Replay faster");
        click("b_speed_minus");
        Require(watch.Speed()==0 && watch.Paused(),"Replay normal rate");
        click("b_play");
        Update(.05);
        Require(!watch.Paused() && s.sim.mTick==10 && fraction==.5f,"Replay resumed");
        Require(watch.Focus(0),"Replay focus");
        Update(.05);
        Require(s.sim.mTick==11 && s.receiver.FocusArmy()==0 && s.db.mSource==255,"Watch first army");
        checkObserver();
        Key(VK_PAUSE);
        Require(watch.Paused() && bar.Paused() && s.input.pause.depth==1,"Replay pause action");
        auto rate=[&](int key,int expected) {
            Key(key);
            Update(0);
            Require(watch.Paused() && watch.Speed()==expected && bar.DisplayedSpeed()==expected &&
                    s.sim.mTick==11 && s.input.pause.depth==1,"Replay keyboard speed and pause");
        };
        rate(VK_OEM_PLUS,0);
        rate(VK_OEM_MINUS,0);
        rate(VK_SUBTRACT,-1);
        rate(VK_MULTIPLY,0);
        rate(VK_ADD,1);
        Require(watch.Paused() && watch.Speed()==1 && !controls.paused,"Replay keyboard hold");
        CheckPauseOptions(false);
        Require(watch.Paused() && watch.Speed()==1 && s.sim.mTick==11 && s.receiver.FocusArmy()==0 &&
                s.db.mSource==255,"Options preserves observer hold and focus");
        checkObserver();
        Key(VK_MULTIPLY);
        Key(VK_PAUSE);
        Require(watch.Speed()==0 && !watch.Paused() && !bar.Paused() &&
                !s.input.pause.depth,"Replay keyboard resume");
        std::puts("Replay menu, pause depth and keypad speed controls passed");
        for (int i=0;i<10;++i) click("b_speed_plus");
        Require(watch.Speed()==10 && bar.DisplayedSpeed()==10,"Replay speed limit");
        Update(.25);
        Require(s.sim.mTick==36,"Replay tenfold time");
        CapturePanel(".fast.png");
        Require(watch.Focus(1),"Follow second replay army");
        Update(.01);
        Require(s.receiver.FocusArmy()==1 && s.receiver.localArmy==1 && s.db.mSource==255 &&
                s.sim.mTick==37,"Second army viewing context");
        checkObserver();
        CapturePanel(".followed.png");
        Require(watch.Focus(0),"Return to first army");
        Update(.01);
        Require(s.receiver.FocusArmy()==0 && s.receiver.localArmy==0 && s.sim.mTick==38,
                "First army viewing context");
        std::puts("Replay local army followed 0, 1 and 0");
        std::string lastClock;
        for (int i=0;i<40 && !watch.Finished();++i) {
            lastClock=bar.Find("label_clock")->style.text;
            Update(.25);
        }
        Update(.25);
        // The base fixture cuts off in play. The menu fixture records
        // the player's explicit quit at tick 485 and a final stop beat.
        // Compare simulation ticks to each original recording separately.
        std::printf("Replay end %u of %u tail %u tick %d published %d stopped %d focus %u\n",
                    stream.Beat(),stream.TotalBeats(),stream.TailFrames(),s.sim.mTick,
                    int(s.client.publishedStop),int(s.receiver.stopped),s.receiver.FocusArmy());
        Require(watch.Finished() && !watch.ReturnToTitle() && s.client.AtReplayEnd() &&
                stream.TotalBeats()==(checkPack.enabled?486u:485u) &&
                s.sim.mTick==(checkPack.enabled?485:486) &&
                s.client.publishedStop && s.receiver.stopped && s.receiver.FocusArmy()==~0u &&
                s.driver.mFocusArmy==-1 && s.sim.mFocusArmy==~0u &&
                bar.Find("b_end_lit")->visible && !lastClock.empty() && bar.Find("label_clock")->style.text==lastClock &&
                !bar.Find("b_speed_plus")->enabled,"Replay last frame held");
        finish();
    }

    void CheckCampaignClock() {
        Require(mission && !mission->virtualTime && !controls.paused,"Live campaign clock setup");
        localClock.Start(s);
        const int lead=int(s.client.queued);
        stockskirmish::Script(s.L,"SessionRequestPause() assert(SessionIsPaused())");
        const int initial=s.sim.mTick;
        for (int i=0;i<24 && s.sim.mPausedBy==-1;++i) Update(.10001);
        Require(s.sim.mPausedBy!=-1 && controls.paused,"Accept campaign pause");
        const auto frozen=s.sim.mTick;
        std::printf("Campaign UI pause requested %d held %d lead %d\n",initial,frozen,lead);
        Require(lead==5 && frozen==initial+lead && !s.client.queued && fraction==1,"Campaign input lead");
        stockskirmish::Script(s.L,R"lua(
            frameProbe={frames=0,game=GetGameTimeSeconds()}
            assert(math.abs(frameProbe.game-(GameTick()+1)*.1)<.0001)
            ForkThread(function()
                frameProbe.wall=CurrentTime()
                WaitSeconds(.35)
                frameProbe.seconds=CurrentTime()-frameProbe.wall
            end)
            ForkThread(function()
                for i=1,32 do
                    WaitFrames(1)
                    frameProbe.frames=i
                end
            end)
        )lua");
        // The first dispatch starts each coroutine. WaitFrames(1) resumes
        // on the next display update, even with no new simulation frame.
        Update(0);
        stockskirmish::Script(s.L,"assert(frameProbe.wall and frameProbe.frames==0)");
        for (int i=1;i<=32;++i) {
            Sleep(17);
            Update(.017);
            Require(s.sim.mTick==frozen && s.sim.mPausedBy!=-1,"Campaign pause advanced simulation");
            lua_getglobal(s.L,"frameProbe");
            lua_getfield(s.L,-1,"frames");
            int count=int(lua_tonumber(s.L,-1));
            lua_pop(s.L,2);
            if (count!=i) std::printf("Campaign UI frame %d observed %d\n",i,count);
            Require(count==i,"Campaign UI failed to advance during pause");
        }
        stockskirmish::Script(s.L,R"lua(
            assert(SessionIsPaused() and GetGameTimeSeconds()==frameProbe.game)
            assert(frameProbe.seconds and frameProbe.seconds>=.3499)
            SessionResume()
            assert(not SessionIsPaused())
        )lua");
        Update(.25);
        Require(s.sim.mTick==frozen && s.sim.mPausedBy!=-1,"Early campaign resume");
        Update(.001);
        Require(s.sim.mTick==frozen+1 && s.sim.mPausedBy==-1,"Accept campaign resume");
        lua_getglobal(s.L,"frameProbe");
        lua_getfield(s.L,-1,"seconds");
        std::printf("Campaign UI pause %d held %d resumed %d frames 32 timer %.6f\n",
                    initial,frozen,s.sim.mTick,double(lua_tonumber(s.L,-1)));
        lua_pop(s.L,2);
        // The PC exposes the unconsumed tick in OnSync and the remainder
        // in the UI thread it starts, both on the very same display update.
        stockskirmish::Script(s.L,R"lua(
            local previous=OnSync
            function OnSync()
                OnSync=previous
                frameProbe.sync=GetGameTimeSeconds()
                previous()
                ForkThread(function()
                    frameProbe.ui=GetGameTimeSeconds()
                    WaitFrames(1)
                    frameProbe.again=true
                end)
            end
        )lua");
        Update(.125);
        stockskirmish::Script(s.L,R"lua(
            assert(frameProbe.ui and not frameProbe.again)
            assert(math.abs(frameProbe.sync-frameProbe.ui-.1)<.0001)
            assert(math.abs(frameProbe.ui-(GameTick()+.25)*.1)<.0001)
        )lua");
        Update(0);
        stockskirmish::Script(s.L,"assert(frameProbe.again) frameProbe=nil");
        // Request from inside the frame being delivered, as a mission
        // result dialog does. No beat should disappear during dispatch.
        stockskirmish::Script(s.L,R"lua(
            local previous=OnSync
            function OnSync()
                OnSync=previous
                previous()
                SessionRequestPause()
                assert(SessionIsPaused())
            end
        )lua");
        Update(.1);
        const int requestTick=s.sim.mTick;
        Require(controls.paused && s.input.pause.depth==1,"OnSync requested a pause");
        for (int i=0;i<lead+2 && s.sim.mPausedBy==-1;++i) Update(.1);
        Require(s.sim.mPausedBy!=-1 && s.sim.mTick==requestTick+lead &&
                !s.client.queued && fraction==1,"OnSync pause kept the full input lead");
        stockskirmish::Script(s.L,"SessionResume()");
        Update(.26);
        Require(!controls.paused && !s.input.pause.depth && s.sim.mPausedBy==-1 &&
                s.sim.mTick==requestTick+lead+1,"Resume after OnSync pause");
    }

    void CheckCampaignFiles(stocksave::Session& slot) {
        Require(mission && mission->test && !IsWindowVisible(host.window) && slot.Campaign() &&
                mission->menu.campaign==expectedCampaign && slot.Operation()==expectedCampaign,
                "Hidden campaign file test");
        const auto& game=slot.Manager().mGame;
        const auto markedTargets=[&](bool checkContacts=false) {
            auto primary=[](const auto& data) {
                return data.mStrategicIcon && data.mStrategicIcon->Name()==
                    "/textures/ui/common/game/strategicicons/icon_objective_primary_rest.dds";
            };
            std::set<unsigned> visible,expected;
            for (auto& [id,record]:s.receiver.Entries()) {
                if (record.object->mDead || !primary(record.data)) continue;
                auto& texture=record.data.mStrategicIcon;
                Require(texture->width && texture->height,"Empty mission marker");
                visible.insert(id);
            }
            std::size_t assigned=0;
            for (auto& [id,e]:s.sim.mEntities->Units()) {
                if (!primary(e->mVariable)) continue;
                ++assigned;
                if (checkContacts && !e->mUnknown1A2 && e->mVariable.mUnknown118 && !e->AsUnit()->IsDead())
                    expected.insert(e->mConstant.mEntity.value);
            }
            if (checkContacts) {
                // A target can be marked before the player discovers it.
                // Enemy markers travel on visible recon contacts, never on
                // the hidden source unit. Check the IDs in both directions.
                const unsigned viewer=s.receiver.FocusArmy();
                Require(viewer<s.sim.mArmies.size(),"Imported campaign viewer");
                for (auto& [id,e]:s.sim.mEntities->Blips()) {
                    auto* contact=e->AsBlip();
                    if (!contact || contact->mUnknown1A2 || viewer>=contact->mPerArmy.size()) continue;
                    const auto& intel=contact->mPerArmy[viewer];
                    auto* source=contact->mSource.Get();
                    if (intel.mVisible && !intel.mDead && source && primary(source->mVariable))
                        expected.insert(contact->mConstant.mEntity.value);
                }
                std::printf("Campaign primary contacts %zu matched %zu tick %d\n",
                            expected.size(),visible.size(),s.receiver.tick);
                Require(expected==visible,"Imported campaign target visibility");
            }
            std::printf("Campaign primary markers %zu tick %d assigned %zu\n",visible.size(),s.receiver.tick,assigned);
            return std::make_pair(assigned,visible.size());
        };
        if (checkCampaignImport) {
            const int start=s.sim.mTick;
            Require(checkPhase<2 && slot.Loaded() && start>0 && mission->readyTick==start &&
                    !mission->loading && !controls.paused && mission->Commander() &&
                    !s.objectives.items.empty(),"Imported campaign checkpoint");
            markedTargets();
            stockskirmish::Script(s.sim.mLua,"assert(ScenarioInfo.type=='campaign')");
            ControlPoint("b_obj_icon_1");
            Render(true);
            PanelClick("btn_acu");
            Require(s.driver.mSelection.Contains(mission->Commander()->mId.value),"Imported commander input");
            for (int i=0;i<8 && s.sim.mTick==start;++i) Update(.1);
            Require(s.sim.mTick==start+1 && s.receiver.tick==start+1 && !WaitingForRestoredWorld(),
                    "Imported campaign first recon update");
            markedTargets(true);
            for (int i=0;i<80 && s.sim.mTick<start+15;++i) Update(.1);
            Require(!s.sim.mStopped && s.sim.mTick==start+15 && s.receiver.tick==s.sim.mTick &&
                    !lua_gettop(s.sim.mLua) && !lua_gettop(s.L),"Imported campaign tick");
            std::printf("Imported campaign %s tick %d to %d\n",checkPhase?"Continue":"Load",start,s.sim.mTick);
            if (!checkPhase) {
                PanelClick("menu");
                PanelClick("b_quit");
                Require(panels.hud.ConfirmingExit(),"Imported mission confirmation");
                PanelClick("b_1_2");
                Require(panels.files.change.kind==SessionChange::Kind::Lobby,"Imported mission return");
            } else {
                CheckCampaignClock();
                host.quit=true;
            }
            ++checkPhase;
            return;
        }
        Require(game.mUnknown158==2 && game.mUnknown15C,"Saved mission settings");
        stockskirmish::Script(s.L,"assert(SessionIsCampaign() and not SessionIsReplay())");
        stockskirmish::Script(s.L,"assert(type(UIToggleScoreboard)=='function' and select('#',UIToggleScoreboard())==0)");
        Key(VK_F2);
        Require(!panels.scores.Board() && !panels.scores.Visible() && !panels.scores.ChatActive(),
                "No match scoreboard in campaign");
        stockskirmish::Script(s.sim.mLua,R"lua(
            for _,key in ipairs({'GetMovieDuration','GetCameraPositionAndZoom','GetCameraRotationAngle'}) do
                local fn=rawget(_G,key)
                local name=__serialize_name_for_object[fn]
                assert(type(fn)=='function' and name and __serialize_object_for_name[name]==fn,key)
            end
        )lua");
        auto& files=panels.files;
        auto& dialog=files.panel;
        auto advance=[&](int target) {
            for (int i=0;i<500 && s.sim.mTick<target;++i) Update(.1);
            Require(!s.sim.mStopped && s.sim.mTick==target && s.receiver.tick==target &&
                    !lua_gettop(s.sim.mLua) && !lua_gettop(s.L),"Campaign save timeline");
            Require(mission->Commander() && !mission->locked && !mission->inactive &&
                    !s.objectives.items.empty() && s.objectives.items.front()->tag=="Objective0",
                    "Campaign commander and objective");
            // OnPostLoad assigns the unit underlay. The next recon update
            // copies it to the enemy blip that is visible to the player.
            if (target>=170) {
                auto [assigned,visible]=markedTargets();
                Require(assigned>0,"Missing Sneak Attack unit underlays");
                if (!slot.Loaded() || target>mission->readyTick)
                    Require(visible>0,"Missing Sneak Attack target markers");
            }
        };
        auto save=[&](const std::string& file,const char* image) {
            PanelClick("menu");
            PanelClick("b_save");
            Require(controls.paused && dialog.Visible(),"Campaign save panel");
            auto label=file.substr(0,file.size()-4);
            for (unsigned char c:label) host.Post(WM_CHAR,c);
            controls.Poll();
            CapturePanel(image);
            PanelClick("b_01");
            if (dialog.Visible()) throw std::runtime_error("Campaign save failed "+dialog.LastError());
            Require(files.lastSaved==file && !files.change && !controls.paused && !panels.hud.MenuVisible() &&
                    LocalSaveSlots::Inspect(file)==LocalSaveSlots::Kind::Campaign,"Campaign file published");
            SavedGameReader reader(file);
            Require(reader.Open() && reader.mHeader.mSessionName=="/maps/SC2_CA_U01/SC2_CA_U01.scmap",
                    "Campaign save must open the terrain in the PC player");
        };
        if (!checkPhase) {
            Require(!slot.Loaded(),"New campaign");
            CheckCampaign();
            advance(170);
            mission->Commander()->AddSelectionSet("checkpoint");
            save(campaignFiles[0],".save.png");
            advance(190);
            PanelClick("menu");
            PanelClick("b_load");
            Require(dialog.Visible(),"Campaign pause load");
            PanelClick("lb_manager");
            Require(dialog.Find("b_02") && dialog.Find("b_02")->enabled,"Editable local campaign row");
            PanelClick("b_02");
            Require(dialog.DialogOpen() && dialog.Find("b_2_2"),"Confirm campaign deletion");
            PanelClick("b_2_2");
            Require(dialog.Visible() && !dialog.DialogOpen() && controls.paused,"Cancel campaign deletion");
            CapturePanel(".pause_load.png");
            PanelClick("b_01");
            Require(files.change.kind==SessionChange::Kind::Load && files.change.file==campaignFiles[0],
                    "Campaign load selection");
            std::printf("Campaign pause load tick %d\n",s.sim.mTick);
        } else if (checkPhase<=3) {
            const int tick=checkPhase==3?240:170;
            Require(slot.Loaded() && mission->readyTick==tick && !mission->loading &&
                    !mission->movie.Active() && !controls.paused && s.sim.mTick==tick,
                    "Campaign resumed without an opening prompt");
            advance(tick);
            Require(WaitingForRestoredWorld(),"Campaign restore first visible beat");
            auto* commander=mission->Commander();
            Require(commander->mSelectionSets.count("checkpoint"),"Restored mission group");
            // Neither a draw nor the options dialog should be required to
            // activate the first objective's hit area on a restored frame.
            ControlPoint("b_obj_icon_1");
            std::printf("Restored objective accepts input before paint tick %d\n",s.sim.mTick);
            Render(true);
            if (checkPhase==1) CheckPauseOptions(false);
            PanelClick("b_obj_icon_1");
            auto* title=panels.Find("label_objective_name");
            auto* popup=panels.Find("g_objective_popup");
            Require(popup && popup->visible && title && title->style.text=="Primary - Sneak Attack",
                    "Restored mission objective");
            if (checkPhase==1) CapturePanel(".restored_objective.png");
            PanelClick("btn_close");
            PanelClick("btn_acu");
            Require(s.driver.mSelection.Contains(commander->mId.value),"Resumed commander input");
            advance(tick+1);
            Require(!WaitingForRestoredWorld(),"Restored campaign still loading");
            advance(checkPhase==3?260:240);
            std::printf("Campaign file phase %u tick %d to %d commander %u\n",checkPhase,tick,s.sim.mTick,
                        commander->mId.value);
            if (checkPhase==1) save(campaignFiles[1],".resave.png");
            PanelClick("menu");
            bool restart=checkPhase==3;
            PanelClick(restart?"b_restart":"b_quit");
            Require(panels.hud.ConfirmingExit(),"Mission confirmation after load");
            if (restart) CapturePanel(".mission_restart.png");
            PanelClick("b_1_2");
            Require(files.change.kind==(restart?SessionChange::Kind::Restart:SessionChange::Kind::Lobby),
                    "Mission exit after load");
        } else {
            Require(checkPhase==4 && !slot.Loaded() && s.sim.mTick==10 &&
                    mission->readyTick==1 && mission->Commander() &&
                    !mission->Commander()->mSelectionSets.count("checkpoint"),"Restarted the saved operation");
            advance(60);
            CapturePanel(".mission_fresh.png");
            std::printf("Campaign restarted %s at tick %d\n",mission->menu.campaign.c_str(),s.sim.mTick);
            host.quit=true;
        }
        ++checkPhase;
    }

    // Only the private test uses a header and session without the world.
    static void IncompleteSlot(const char* name,SSavedGameHeader header) {
        stocksave::detail::NewFile target(name);
        SavedGameWriter writer(target.Temporary(),"Skirmish");
        Require(writer.Begin(std::move(header)),"Incomplete slot fixture header");
        auto groups=std::make_shared<SSessionSaveData>();
        groups->mVersion2=true;
        writer.WriteSession(groups,{});
        writer.Complete({true,{}});
        target.Publish();
    }
    static void MissingLaunch() {
        SSavedGameHeader header;
        header.mArmies.push_back({"Player"});
        IncompleteSlot("MissingLaunch.sav",std::move(header));
    }
    static void MissingMap(const stocksave::Session& slot) {
        auto launch=slot.Original().Restart();
        ScriptState scratch;
        auto* L=scratch.Get();
        auto scenario=LuaDecode(launch->mScenarioInfo,L);
        Require(scenario.Push() && lua_istable(L,-1),"Missing map fixture scenario");
        lua_pushliteral(L,"/maps/SC2_MP_999/SC2_MP_999.scmap");
        lua_setfield(L,-2,"map");
        lua_pop(L,1);
        launch->mScenarioInfo=LuaEncode(scenario);
        IncompleteSlot("MissingMap.sav",CaptureGameHeader("Skirmish",0,{"Player","AI"},scenario,launch));
        auto file=stocksave::detail::ReadSlot("MissingMap.sav",L);
        Require(stocksave::detail::Field(LuaDecode(file.mInfo->mScenarioInfo,L),"map")==
                "/maps/SC2_MP_999/SC2_MP_999.scmap","Missing map fixture has a readable launch");
    }
    void CheckFiles(stocksave::Session& slot) {
        auto* commander=s.receiver.FindUnit({0});
        Require(commander && commander->mBlueprint->mBlueprintId=="ucl0001","Open Palms Cybran commander");
        auto& files=panels.files;
        const auto stem="Resume_"+std::to_string(GetCurrentProcessId());
        // Keep only coordinates across the two independent worlds. Loading
        // assigns fresh command IDs and must not reissue the player's orders.
        static gpg::Vector3 route[2];
        auto checkQueue=[&](bool restored) {
            auto& queue=*commander->mQueue;
            std::printf("Open Palms %s tick %d queued %u at %.3f %.3f\n",
                        restored?"restored":"saving",s.sim.mTick,unsigned(queue.Count()),
                        commander->mPosition.x,commander->mPosition.z);
            Require(queue.Count()==2,"Expected two queued moves");
            for (unsigned i=0;i<2;++i) {
                auto* order=queue.Commands()[i].Get();
                Require(order && !order->mPending && order->Type()==UNITCOMMAND_FormMove,
                        "Confirmed move before and after load");
                auto point=order->Target(s.orders.entities).Position();
                if (!restored) route[i]=point;
                Require(route[i].x==point.x && route[i].z==point.z,"Loaded waypoint destination");
            }
        };
        auto& dialog=files.panel;
        auto show=[&](const char* name) {
            PanelClick(name);
            if (!dialog.Visible()) throw std::runtime_error(std::string("File panel ")+name);
            for (auto* key:{"label_title","label_b01","label_b02","label_b03"}) {
                auto* label=dialog.Find(key);
                Require(label && !label->style.text.empty() &&
                        label->style.text.find("<LOC ")==std::string::npos,"File panel caption");
            }
        };
        auto type=[&](const std::string& name) {
            for (unsigned char c:name) host.Post(WM_CHAR,c);
            controls.Poll();
        };
        Update(0);
        Render(true);
        if (!checkPhase) {
            Require(!slot.Loaded() && s.sim.mTick==10,"Fresh match");
            commander->AddSelectionSet("primary");
            while (s.sim.mTick<37) Beat();
            Update(0);
            PanelClick("btn_acu");
            Require(s.driver.mSelection.Contains(0),"Select moving commander");
            auto start=commander->mPosition;
            for (float dz:{0.f,7.f}) {
                auto target=start+gpg::Vector3{8,0,dz};
                target.y=s.sim.mMap->SurfaceHeight(target.x,target.z);
                Click(target,true,dz!=0);
            }
            while (s.sim.mTick<45) Beat();
            Require(commander->mPosition.x>start.x+.1f,"Commander moving at save");
            checkQueue(false);
            Update(0);
            PanelClick("menu");
            show("b_load");
            Key(VK_ESCAPE);
            Require(dialog.Visible() && controls.paused,"Escape preserves Load");
            PanelClick("b_03");
            Require(!dialog.Visible() && !panels.hud.MenuVisible() && !controls.paused,"Back from Load");
            PanelClick("menu");
            show("b_save");
            Require(dialog.Find("edit_name") && dialog.Find("edit_name")->style.text.empty(),
                    "New skirmish save has a blank name");
            PanelClick("b_01");
            Require(dialog.DialogOpen() && controls.paused && !files.change && files.lastSaved.empty(),
                    "Blank name prompts without saving");
            PanelClick("b_1_1");
            Require(!dialog.DialogOpen() && dialog.Visible() && controls.paused,
                    "Blank name warning returns to Save");
            auto edit=ControlPoint("edit_name");
            host.Post(WM_KEYDOWN,VK_CONTROL);
            host.Post(WM_KEYDOWN,VK_SHIFT);
            host.Post(WM_MOUSEMOVE,MK_CONTROL|MK_SHIFT,edit);
            host.Post(WM_LBUTTONDOWN,MK_LBUTTON|MK_CONTROL|MK_SHIFT,edit);
            controls.Poll();
            Require(files.modifiers==3 && panels.panelButtons==MK_LBUTTON,"Save name mouse capture");
            host.Post(WM_KEYUP,VK_CONTROL);
            host.Post(WM_KEYUP,VK_SHIFT);
            host.Post(WM_KEYDOWN,VK_RETURN);
            host.Post(WM_KEYUP,VK_RETURN);
            controls.Poll();
            Require(!files.modifiers && dialog.Visible() && !dialog.DialogOpen() &&
                    panels.panelButtons==MK_LBUTTON,"Save name modifiers during click");
            host.Post(WM_LBUTTONUP,0,edit);
            host.Post(WM_CAPTURECHANGED);
            controls.Poll();
            Require(!panels.panelButtons && !files.modifiers,"Save name release");
            std::puts("Save name released Ctrl and Shift while holding the mouse");
            type(stem);
            Require(dialog.Find("edit_name")->style.text==stem,"Reacquire name focus after empty Save");
            std::puts("Re-entered filename after empty Save warning");
            CapturePanel(".save.png");
            PanelClick("b_01");
            if (dialog.Visible()) throw std::runtime_error("Save failed "+dialog.LastError());
            Require(files.lastSaved==stem+".sav" && !files.change && !controls.paused &&
                    !panels.hud.MenuVisible() && s.sim.mTick==45,"Return after paused save");
            PanelClick("menu");
            show("b_save");
            Require(dialog.Find("edit_name")->style.text==stem,"Keep the previous save name");
            Key(VK_RETURN);
            Require(!dialog.DialogOpen(),"Enter does not confirm a file operation");
            PanelClick("b_01");
            Require(dialog.Visible() && dialog.DialogOpen() && dialog.Find("b_2_2") &&
                    dialog.Find("b_2_2")->visible,"Confirm replacing a local save");
            CapturePanel(".duplicate.png");
            PanelClick("b_2_2");
            Require(dialog.Visible() && !dialog.DialogOpen(),"Decline overwrite");
            PanelClick("b_03");
            Require(!dialog.Visible() && !controls.paused && !panels.hud.MenuVisible(),"Leave save selector");

            // Replace only the slot just created by this isolated test.
            // A second selection set distinguishes it from the initial copy.
            commander->AddSelectionSet("replacement");
            PanelClick("menu");
            show("b_save");
            Require(dialog.Rows() && dialog.Rows()->Count()==1 && dialog.Rows()->items[0]==stem,
                    "Local overwrite row");
            PanelClick("lb_manager");
            PanelClick("b_01");
            Require(dialog.Visible() && dialog.DialogOpen(),"Select existing slot for overwrite");
            PanelClick("b_1_2");
            Require(!dialog.Visible() && !controls.paused && files.lastSaved==stem+".sav" &&
                    s.sim.mTick==45,"Confirmed save replacement");
            std::puts("Overwrite accepted and returned to skirmish");
            for (int i=0;i<20;++i) Beat();
            Update(0);
            PanelClick("menu");
            MissingLaunch();
            MissingMap(slot);
            show("b_load");
            auto* rows=dialog.Rows();
            Require(rows && rows->Count()==3,"All saves shown");
            auto row=[&](const std::string& name) {
                auto it=std::find(rows->items.begin(),rows->items.end(),name);
                Require(it!=rows->items.end(),"Selected save row");
                return int(it-rows->items.begin());
            };
            for (auto name:{"MissingLaunch","MissingMap"}) {
                int bad=row(name);
                PanelClick("lb_manager",false,0,bad);
                PanelClick("b_01");
                Require(dialog.Visible() && dialog.DialogOpen() && !files.change && !files.change.prepared &&
                        rows->Selected()==bad && controls.paused && s.sim.mTick==65 &&
                        dialog.LastError().find(name)!=std::string::npos,"Reject invalid save in place");
                CapturePanel(std::string(name)=="MissingMap"?".absent.png":".invalid.png");
                PanelClick("b_1_1");
                Require(dialog.Visible() && !dialog.DialogOpen() && controls.paused && rows->Selected()==bad,
                        "Dismiss save error without resuming");
                std::printf("%s kept pause menu at tick %d\n",name,s.sim.mTick);
            }
            PanelClick("lb_manager",false,0,row(stem));
            CapturePanel(".load.png");
            PanelClick("b_01");
            Require(files.change.kind==SessionChange::Kind::Load && files.change.prepared &&
                    files.change.file==stem+".sav" &&
                    s.sim.mTick==65 && !host.quit,"Load chosen from a later tick");
            std::printf("Load requested tick %d\n",s.sim.mTick);
        } else if (checkPhase==1) {
            Require(slot.Loaded() && s.sim.mTick==45 && commander->mSelectionSets.count("primary") &&
                    commander->mSelectionSets.count("replacement") && launch.map.id=="sc2_mp_002" && launch.start==3 && launch.enemyStart==6 &&
                    launch.match.sides.size()==2 && ai,"Reload map, army and named selection");
            CapturePanel(".loaded.png");
            checkQueue(true);
            auto distance=[&](unsigned index) {
                auto here=commander->mPosition;
                return std::hypot(here.x-route[index].x,here.z-route[index].z);
            };
            float nearest=distance(0);
            for (int i=0;i<90;++i) {
                Beat();
                nearest=std::min(nearest,distance(0));
            }
            Update(0);
            std::printf("Resumed tick %d move waypoints %.3f %.3f remaining %u\n",
                        s.sim.mTick,nearest,distance(1),unsigned(commander->mQueue->Count()));
            Require(s.sim.mTick==135 && nearest<1.5f && distance(1)<1.f &&
                    !commander->mQueue->First(),"Complete loaded route without player input");
            PanelClick("btn_acu");
            Require(s.driver.mSelection.Contains(0),"Loaded selection");
            auto goal=commander->mPosition;
            goal.x-=8;
            goal.y=s.sim.mMap->SurfaceHeight(goal.x,goal.z);
            Click(goal,true);
            for (int i=0;i<90;++i) Beat();
            Update(0);
            auto at=commander->mPosition;
            std::printf("Resumed tick %d move %.2f %.2f expected %.2f %.2f\n",
                        s.sim.mTick,at.x,at.z,goal.x,goal.z);
            Require(s.sim.mTick==225 && std::hypot(at.x-goal.x,at.z-goal.z)<1.f,"Move after load");
            PanelClick("menu");
            PanelClick("b_restart");
            Require(panels.hud.ConfirmingExit(),"Restart confirmation");
            PanelClick("b_2_2");
            Require(panels.hud.MenuVisible() && !files.change,"Restart cancelled");
            PanelClick("b_restart");
            CapturePanel(".restart.png");
            PanelClick("b_1_2");
            Require(files.change.kind==SessionChange::Kind::Restart && !host.quit,"Restart requested");
        } else {
            Require(!slot.Loaded() && s.sim.mTick==10 && !commander->mSelectionSets.count("primary") &&
                    launch.map.id=="sc2_mp_002" && ai && launch.start==3 && launch.enemyStart==6,
                    "Restarted match");
            for (int i=0;i<20;++i) Beat();
            Update(0);
            CapturePanel(".restarted.png");
            std::printf("Restarted %s tick %d\n",launch.map.id.c_str(),s.sim.mTick);
            Require(!IsWindowVisible(host.window),"Hidden file test");
            host.quit=true;
        }
        ++checkPhase;
    }
    void Exercise() {
        Require(!IsWindowVisible(host.window),"Visibility at startup");
        host.Post(WM_KEYDOWN,VK_SHIFT);
        host.Post(WM_KEYDOWN,VK_CONTROL);
        controls.Poll();
        stockskirmish::Script(s.L,
            "assert(IsKeyDown('Shift') and IsKeyDown('Control') and not IsKeyDown('Escape')) "
            "assert(KeycodeMSWToMaui(16)==306 and KeycodeMauiToMSW(308)==17)");
        host.Post(WM_KILLFOCUS);
        controls.Poll();
        stockskirmish::Script(s.L,"assert(not IsKeyDown('Shift') and not IsKeyDown('Control'))");
        std::puts("Maui key modifiers, translation and focus loss passed");
        Render(true);
        Require(fog.Enabled(),"Expected player fog");
        std::printf("Player fog enabled at tick %d\n",s.sim.mTick);
        auto shadow=shadows.Counts();
        Require(shadow.casters && shadow.draws,"Player shadow submission");
        std::printf("Player shadows %u casters %u draws %u texture\n",
                    shadow.casters,shadow.draws,shadows.Layout().color.width);
        // Use the same console commands as the PC advanced video setters.
        auto change=[&](int level,int waterLevel,unsigned size) {
            auto command="ConExecute('shadow_Fidelity "+std::to_string(level)+
                         "') ConExecute('water_Fidelity "+std::to_string(waterLevel)+"')";
            stockskirmish::Script(s.L,command.c_str());
            Render(true);
            auto& map=shadows.Layout();
            std::printf("Video shadows %d size %u draws %u water %d tick %d\n",
                        level,map.color.width,shadows.Counts().draws,water.Quality(),s.sim.mTick);
            Require(map.color.width==size && map.Enabled()==bool(level) &&
                    bool(shadows.Counts().draws)==bool(level) && water.Quality()==waterLevel &&
                    (waterLevel>1 || !water.Reflecting()),"PC video options applied to scene");
        };
        int savedShadows=CD3DDevice::shadowFidelity,savedWater=CD3DDevice::waterFidelity;
        auto size=shadows.Layout().color.width;
        change(0,1,4);
        change(1,2,1024);
        change(savedShadows,savedWater,size);
        auto count=decals.Counts();
        std::printf("Terrain decals %u groups %u draws %u indices %u\n",count.retained,count.groups,
                    count.draws,count.indices);
        Require(count.retained==72 && count.draws>0 && count.indices>0,"First player decals");
        auto& commander=*s.receiver.FindUnit({0});
        Click(commander.mPosition);
        Require(s.driver.mSelection.Contains(0),"Player selection");
        Render();
        std::printf("Player selection %zu markers %u bars %u\n",s.view.selected.size(),
                    hud.bracketCount,hud.barCount);
        Require(s.view.selected.size()==1 && hud.bracketCount>0,"Commander indicator");
        CheckWorldIndicators();
        Require(!panels.hud.MapVisible(),"New skirmish profile starts minimized");
        PanelClick("b_minimap");
        Render(true);
        Require(panels.hud.MapVisible(),"Open the minimap on the first click");
        CheckRangeControls(commander);
        CheckPanels(commander);
        CheckGroups();
        CheckKeyboard();
        Key(VK_PAUSE);
        auto start=s.sim.mTick;
        Update(.25);
        Require(s.sim.mTick==start,"Pause");
        Key(VK_PAUSE);
        auto before=v.controller.TargetDistance();
        POINT pt{LONG(width/2),LONG(height/2)};
        ClientToScreen(host.window,&pt);
        host.Post(WM_MOUSEWHEEL,MAKEWPARAM(0,WHEEL_DELTA),MAKELPARAM(pt.x,pt.y));
        controls.Poll();
        Update(.04);
        Render();
        Require(v.controller.TargetDistance()<before,"Mouse wheel");
        FocusTestCommander();
        auto from=v.controller.Focus();
        host.Post(WM_KEYDOWN,VK_RIGHT);
        controls.Poll();
        Update(.05);
        host.Post(WM_KEYUP,VK_RIGHT);
        controls.Poll();
        auto pan=v.controller.Focus();
        Require(pan.x>from.x,"Camera pan");
        auto limits=v.controller.settings;
        auto distance=v.controller.MaxDistance();
        auto zoomAfterPan=v.controller.TargetDistance();
        Key(VK_HOME);
        Require(v.controller.Focus().x==pan.x && v.controller.Focus().z==pan.z &&
                v.controller.TargetDistance()==zoomAfterPan &&
                v.controller.settings.extraWidth==limits.extraWidth &&
                v.controller.settings.minPitch==limits.minPitch &&
                v.controller.settings.zoomAmount==limits.zoomAmount &&
                v.controller.MaxDistance()==distance,"Unbound Home must preserve the PC view");
        FocusTestCommander();
        auto home=v.controller.Focus();
        std::printf("HUD pan %.9g %.9g %.9g %.9g %.9g %.9g\n",
                    from.x,from.z,pan.x,pan.z,home.x,home.z);
        std::printf("Window hidden, selection, pause, wheel, pan and home passed\n");

        v.Focus(commander.mPosition.x,commander.mPosition.z,330);
        Render(true);
        std::printf("Strategic icons %u resources %u at distance %.0f\n",
                    worldIcons,worldResources,v.controller.Distance());
        Require(worldIcons>=3 && worldResources>0,"Strategic zoom");
        FocusTestCommander();
        Render();
        CheckRoute(commander);
        CheckPatrol(commander);
        construction.Select("uub0702");
        Require(GetUserCommandMode(s.L).name=="build","Generator placement mode");
        auto site=gpg::Vector3{662,s.sim.mMap->TerrainSample(662,351),351};
        Hover(site,draw::PlacementState::Valid);
        const auto previewTick=s.sim.mTick;
        auto* queuedBeforeReset=commander.mQueue->First();
        const auto previousSite=placement.Ghosts().front().position;
        host.Post(WM_MOUSEMOVE,0,ControlPoint("buildbar_slot1"));
        controls.Poll();
        Render(true);
        Require(panels.Over() && placement.Ghosts().size()==1 &&
                placement.Ghosts().front().position.x==previousSite.x &&
                placement.Ghosts().front().position.z==previousSite.z &&
                placement.Tiles() && placement.ModelDraws() &&
                commander.mQueue->First()==queuedBeforeReset,
                "Keep the placement preview over the construction bar");
        host.ExerciseReset();
        Hover(site,draw::PlacementState::Valid);
        Require(s.sim.mTick==previewTick && GetUserCommandMode(s.L).name=="build" &&
                commander.mQueue->First()==queuedBeforeReset,"Restore placement without issuing an order");
        std::puts("Building preview restored after display reset");
        Click(site);
        auto* build=commander.mQueue->First();
        Require(build && build->mPending && build->Type()==UNITCOMMAND_BuildMobile,"Build prediction");
        Render();
        CheckBuildOrder(*build);
        // Keep the particle queue active even in the accelerated test. Wait
        // for the construction textures at one known point during the build.
        for (int i=0;i<170;++i) {
            Update(.1);
            if (i==45) Render(true);
            else if (!(i%4)) Render();
        }
        bool complete=false;
        auto* bp=s.sim.mRules->FindUnit(RResId("uub0702"));
        for (auto& [id,e]:s.sim.mEntities->Units()) {
            auto* u=e->AsUnit();
            if (!u || u->GetUnitBlueprint()!=bp || u->IsBeingBuilt()) continue;
            auto p=u->GetPosition();
            if (p.x==site.x && p.z==site.z) complete=true;
        }
        Require(complete && !commander.mQueue->First(),"Completed generator");
        Render(true);
        construction.Select("uub0702");
        Hover(site,draw::PlacementState::Blocked);
        Key(VK_ESCAPE);
        Render();
        Require(!host.quit && placement.Ghosts().empty() && !commander.mQueue->First(),
                "Cancel placement without issuing");
        auto& fx=effects.Counts();
        std::printf("Construction effects %llu particles %llu beams %llu draws\n",
                    fx.particleQuads,fx.beamQuads,fx.draws);
        Require(fx.particleQuads && fx.beamQuads && fx.draws,"Construction effects");
        std::printf("Window build completed at %.0f %.0f tick %d\n",site.x,site.z,s.sim.mTick);
        auto dest=commander.mPosition+gpg::Vector3{5,0,-4};
        dest.y=s.sim.mMap->SurfaceHeight(dest.x,dest.z);
        Click(dest,true);
        auto* move=commander.mQueue->First();
        Require(move && move->Type()==UNITCOMMAND_FormMove && move->mPending,"Right click move");
        for (int i=0;i<120;++i) { Update(.1); if (!(i%12)) Render(); }
        auto p=commander.mPosition;
        Require(!commander.mQueue->First() && std::hypot(p.x-dest.x,p.z-dest.z)<2,"Move result");
        Render(true);
        Require(!lua_gettop(s.L) && !lua_gettop(s.sim.mLua),"Lua stack balance");
        std::printf("Window move to %.3f %.3f tick %d frames %u\n",p.x,p.z,s.sim.mTick,draws);
        Production();
        CheckResearch();
        CheckHunker();
        CheckCountdown();
        CheckPings();
        CheckHudTips();
        Require(!lua_gettop(s.L) && !lua_gettop(s.sim.mLua),"Lua after factory commands");
        v.library.Verify();
        auto tick=s.sim.mTick;
        auto frame=draws;
        Play();
        Require(s.sim.mTick>tick && draws==frame+32,"Real-time game loop");
        std::printf("Timed window loop %u frames %d ticks\n",draws-frame,s.sim.mTick-tick);
        Require(host.quit && !IsWindowVisible(host.window),"Hidden window shutdown");
    }
};

// Start from a menu launch, restart via the stock confirmation and
// load the first match again. These paths own different client managers
// and must each publish a valid first frame for the same local player.
struct MenuSessionCheck {
    bool enabled=false;
    unsigned phase=0;
    std::string saved;
    std::vector<std::string> teams;
    std::string scenario;

    void CheckScores(Player& player,bool loaded) {
        auto& scores=player.panels.scores;
        auto& hud=player.panels.hud;
        const auto tick=player.s.sim.mTick;
        Require(!player.controls.paused && !scores.Visible() && !scores.ChatActive(),"Scoreboard start");
        auto& options=player.panels.options;
        for (int attempt=0;attempt<2;++attempt) {
            if (attempt) {
                // Release the camera key in another window. Losing only
                // mouse capture, as on an ordinary click, must not do this.
                player.host.Post(WM_KEYDOWN,VK_RIGHT);
                player.host.Post(WM_KEYDOWN,VK_F1);
                player.controls.Poll();
                player.host.Post(WM_CAPTURECHANGED);
                player.controls.Poll();
                auto& keys=player.controls.keys;
                Require(options.Visible() && keys[VK_RIGHT] && keys[VK_F1],"F1 held camera chord");
                player.host.Post(loaded?WM_CANCELMODE:WM_KILLFOCUS);
                player.controls.Poll();
                Require(options.Visible() && !keys[VK_RIGHT] && !keys[VK_F1] && !player.panels.worldButtons &&
                        !player.panels.panelButtons && player.s.sim.mTick==tick,"F1 world focus cleanup");
                std::printf("F1 %s cleared held world keys at tick %d\n",loaded?"cancel":"focus loss",tick);
            } else player.Key(VK_F1);
            Require(options.Visible() && options.Find("scrollbar_down") && !options.Find("btn_controls") &&
                    !player.controls.keys[VK_F1] && !player.controls.paused && !hud.MenuVisible(),
                    "F1 first-use bindings and key release");
            if (!attempt && !loaded) player.CapturePanel(".hotkeys.png");
            player.Key(VK_ESCAPE);
            Require(options.StandaloneBindings(),"Escape leaves F1 open");
            player.PanelClick("b_ok");
            Require(!options.Visible() && !hud.MenuVisible() && !player.controls.paused &&
                    !player.host.quit,"Standalone F1 dismiss");
        }
        player.Key(VK_RETURN);
        Require(!scores.ChatActive(),"No Return chat in local games");
        player.Key(VK_F2);
        player.Update(0);
        auto* board=scores.Board();
        auto* heading=scores.Find("label_scoreboard");
        Require(board && scores.Visible() && heading && !board->multiplayer &&
                !player.controls.paused && !hud.MenuVisible(),"F2 scoreboard");
        player.CapturePanel(loaded?".loaded.scores.png":".scores.png");
        std::printf("Scoreboard %s tick %d %s\n",loaded?"loaded":"restart",tick,heading->style.text.c_str());
        Require(heading->style.text=="Assassination" && !scores.Find("g_player3")->visible,
                "Skirmish score layout");
        for (unsigned i=0;i<2;++i) {
            const auto& row=board->rows[i];
            Require(row.player && row.group && row.group->visible && row.name && !row.name->style.text.empty() &&
                    !row.mic->visible && !row.micMuted->visible && !row.ping->visible && !row.sim->visible,
                    "Populated local scoreboard row");
            std::printf("Scoreboard army %d %s\n",row.army,row.name->style.text.c_str());
        }
        Require(board->rows[0].army!=board->rows[1].army,"Distinct score rows");
        player.Key(VK_F2);
        Require(!scores.Visible() && !player.controls.paused,"F2 close scoreboard");
        player.Key(VK_F2);
        Require(scores.Visible(),"F2 reopen scoreboard");
        auto beat=player.s.client.beat;
        player.Key(VK_F10);
        player.Update(.2);
        Require(!scores.Visible() && hud.MenuVisible() && player.controls.paused &&
                player.s.sim.mTick==tick && player.s.client.beat==beat+1 &&
                player.s.sim.mPausedBy==0 && !player.s.input.pad.secondActive,
                "F10 replaces scoreboard with pause");
        player.Key(VK_F10);
        Require(!hud.MenuVisible() && !player.controls.paused && !scores.Visible(),"F10 resume");
    }
    void Run(Player& player,stocksave::Session& slot,FrontendOptions& options) {
        auto& session=player.s;
        auto& data=slot.Original();
        auto* commander=session.receiver.FindUnit({0});
        Require(!IsWindowVisible(player.host.window),"Menu test became visible");
        if (checkPack.map) {
            stockdlc::CheckWorld(session,checkPack.enabled);
            Require(player.panels.files.dlc==checkPack.enabled,"DLC file mode after session change");
        }
        Require(commander && commander->mBlueprint->mBlueprintId=="uul0001" && ai &&
                launch.map.id==(checkPack.enabled?checkPack.map:"sc2_mp_105") && launch.match.sides.size()==2 &&
                launch.match.sides[0].personality.empty() && launch.match.sides[1].personality=="Normal",
                "Menu seats after session transition");
        auto& change=player.panels.files.change;
        if (phase==0) {
            Require(!slot.Loaded() && data.mRandomSeed==1234,"Fresh menu seed");
            teams=data.mTeamInfo;
            scenario=data.mScenarioInfo;
            CheckMap(player,launch,output);
            commander->AddSelectionSet("menu");
            auto stem="Menu_"+std::to_string(GetCurrentProcessId());
            saved=stem+".sav";
            // Exercise the mouse route through the pause and save menus.
            // A direct call to Session::Save would miss the progress frame.
            player.PanelClick("menu");
            player.PanelClick("b_save");
            auto& files=player.panels.files;
            Require(files.panel.Visible() && player.controls.paused,"Pause menu save");
            for (unsigned char c:stem) player.host.Post(WM_CHAR,c);
            player.controls.Poll();
            player.PanelClick("b_01");
            Require(!files.panel.Visible() && files.lastSaved==saved && !player.controls.paused &&
                    !player.panels.hud.MenuVisible() && !change,"Completed menu save");
            std::printf("Menu saved %s tick %d\n",saved.c_str(),session.sim.mTick);
            if (checkPack.map) {
                auto packs=player.panels.files.packs;
                Require(LocalSaveSlots::Resolve(saved,LocalSaveSlots::Kind::Skirmish,false).empty() &&
                        !SkirmishFileCheck::Read(saved,false,packs) &&
                        !SkirmishFileCheck::Read(saved,true,{}),"DLC save unavailable outside the selected pack");
            }
            Player::MissingLaunch();
            player.PanelClick("menu");
            player.PanelClick("b_restart");
            Require(player.panels.hud.ConfirmingExit(),"Menu restart confirmation");
            player.PanelClick("b_1_2");
            Require(change.kind==SessionChange::Kind::Restart && !player.host.quit,"Menu restart request");
        } else {
            Require(data.mTeamInfo==teams && data.mScenarioInfo==scenario,"Menu launch tables changed");
            player.Update(0);
            player.Render(true);
            if (phase==1) {
                Require(!slot.Loaded() && session.sim.mTick==10 &&
                        !commander->mSelectionSets.count("menu"),"Menu restart state");
                // Keep the DLC recording long enough for the full observer test.
                const int beats=checkPack.enabled?475:10;
                for (int i=0;i<beats;++i) player.Beat();
                player.Update(0);
                std::printf("Menu restarted tick %d\n",session.sim.mTick);
                CheckScores(player,false);
                player.CheckPauseOptions(true,true,&options);
                player.PanelClick("menu");
                player.PanelClick("b_quit");
                Require(player.panels.hud.ConfirmingExit(),"Menu end confirmation");
                player.PanelClick("b_1_2");
                player.CheckResults();
                Require(change.kind==SessionChange::Kind::Lobby && !player.host.quit &&
                        !player.panels.hud.PauseMenu().Requested(),"Results clear pause before returning to title");
            } else {
                Require(phase==2 && slot.Loaded() && data.mRandomSeed==1234 && session.sim.mTick==30 &&
                        commander->mSelectionSets.count("menu"),"Menu restore state");
                player.PanelClick("btn_acu");
                Require(session.driver.mSelection.Contains(0),"Restored commander selection");
                auto goal=commander->mPosition;
                goal.x+=8;
                player.Click(goal,true);
                for (int i=0;i<90;++i) player.Beat();
                player.Update(0);
                auto position=commander->mPosition;
                Require(session.sim.mTick==120 && std::hypot(position.x-goal.x,position.z-goal.z)<1.f,
                        "Resumed commander movement");
                player.CapturePanel(".resumed.png");
                CheckScores(player,true);
                player.CheckPauseOptions(false,false,&options);
                std::printf("Menu resumed tick 30 to %d move %.2f %.2f\n",session.sim.mTick,position.x,position.z);
                player.PanelClick("menu");
                player.PanelClick("b_quit");
                Require(player.panels.hud.ConfirmingExit(),"Loaded menu end confirmation");
                player.PanelClick("b_1_2");
                const int summaryTick=session.sim.mTick;
                player.CheckResults(false,true);
                Require(change.kind==SessionChange::Kind::Lobby && !player.host.quit && summaryTick==120,
                        "Loaded summary exit");
                std::printf("Loaded results players 2 tick %d replay disabled\n",summaryTick);
                player.host.quit=true;
            }
        }
        ++phase;
    }
} menuCheck;

void ObserveReplay(Sim& sim,freshproduction::LocalClient& client,stockreplay::Playback& playback,
                   std::unique_ptr<MatchLoading>& loading,MenuLaunchState* retained) {
    Require(loading && retained,"Replay launch requires a title selection");
    SetLoadingTransition(sim.mLua,loading->screen.Transition());
    retained->Recover(launch,playback.Match());
    launch.menuSpeed=false;
    VisionDB vision(float(sim.mMap->Width()),float(sim.mMap->Height()));
    stockworld::Session s(sim,client,&retained->context.prefs);
    s.receiver.vision=&vision;
    loading->Update();
    Player p(*window,s,nullptr,nullptr,&playback,retained);
    p.PrepareInitialView(loading.get());
    loading->Finish();
    loading.reset();
    if (!window->quit) {
        if (exercise && checkPack.enabled) {
            Require(stockdlc::OfficialMod(s.L) && stockdlc::OfficialMod(sim.mLua) &&
                    sim.mArmies.at(0)->mResearch.size()==324,"Replay keeps Infinite War rules");
            std::printf("DLC observer %s research 324\n",launch.match.id.c_str());
        }
        if (exercise) p.CheckReplay(playback);
        else p.Play();
    }
    nextSession=p.panels.TakeChange();
    client.onFrame={};
}

void Observe(Sim& sim,freshproduction::LocalClient& client,stocksave::Session& slot,
             std::unique_ptr<MatchLoading>& loading,CampaignServices* services,MatchRecording& recording,
             MenuLaunchState* retained) {
    auto* campaign=services?&services->menu:nullptr;
    if (loading) SetLoadingTransition(sim.mLua,loading->screen.Transition());
    Require(bool(campaign)==slot.Campaign(),"Saved game type does not match the selected menu");
    if (slot.Loaded()) {
        if (campaign) {
            Require(bool(loading),"Campaign loading scene");
            campaign->campaign=slot.Operation();
            launch.match.id=campaign->campaign;
            launch.menuSpeed=false;
            ai=true;
            if (!slot.ScriptCampaign()) {
                const auto& game=slot.Manager().mGame;
                std::printf("Campaign restore %s tick %d difficulty %d skip %d\n",campaign->campaign.c_str(),
                            sim.mTick,int(game.mUnknown158),int(game.mUnknown15C));
            }
        } else {
            auto seats=stockreplay::detail::Describe(slot.Original(),ai);
            if (retained) retained->Recover(launch,std::move(seats));
            else launch.Recover(std::move(seats));
        }
    }
    if (slot.ScriptCampaign()) {
        // These switches come from SinglePlayerLaunch's scenario options.
        auto* L=sim.mLua;
        lua_getglobal(L,"ScenarioInfo");
        lua_getfield(L,-1,"Options");
        lua_getfield(L,-1,"Difficulty");
        lua_getfield(L,-2,"NoNIS");
        lua_getfield(L,-3,"NoFMV");
        std::printf("PC operation %s difficulty %d skip %d nofmv %d tick %d\n",slot.Operation().c_str(),
                    int(lua_tointeger(L,-3)),lua_toboolean(L,-2),lua_toboolean(L,-1),sim.mTick);
        lua_pop(L,5);
    }
    VisionDB vision(float(sim.mMap->Width()),float(sim.mMap->Height()));
    stockworld::Session s(sim,client,retained?&retained->context.prefs:nullptr);
    // SessionIsCampaign reads the active session manager. A campaign
    // restore owns its saved manager record and has no pending launch.
    if (campaign && !slot.ScriptCampaign()) {
        if (slot.Loaded()) {
            const auto& saved=slot.Manager();
            s.launch.manager=GameSessionManager::Create(saved.mGame,saved.mIndex);
        } else if (campaign->pending) s.launch.manager=campaign->pending->mManager;
        Require(s.launch.manager && s.launch.manager->IsCampaign(),"Campaign session manager");
    } else s.launch.manager=slot.SkirmishManager();
    if (!recording.Attach(s)) std::printf("Replay unavailable %s\n",recording.LastError().c_str());
    s.receiver.vision=&vision;
    if (loading) loading->Update();
    std::unique_ptr<CampaignPlayer> mission;
    if (campaign) mission=std::make_unique<CampaignPlayer>(s,*services,loading,slot.Loaded());
    Player p(*window,s,&slot,mission.get(),nullptr,retained,&recording);
    p.PrepareInitialView(loading.get());
    if (mission && mission->test) {
        stockcampaign::CheckCampaignRules(campaign->campaign.c_str(),slot.Original(),*sim.mRules,sim.mLua);
        stockcampaign::CheckCampaignResearch(sim.mLua,s.L);
    }
    if (loading && (!mission || slot.Loaded())) {
        if (mission) mission->readyTick=sim.mTick;
        loading->Finish();
        if (loading->test) stockskirmish::Script(sim.mLua,"assert(UIGetTransitionToGame())");
        loading.reset();
    }
    if (window->quit) return;
    // Observe the active worlds on both sides of a restart. The menu
    // header alone cannot establish which armies were instantiated.
    auto reportRoster=[&](const char* phase) {
        if (mission) return;
        std::printf("Restart world %s %d %s %zu %u\n",phase,sim.mTick,launch.match.id.c_str(),
                    sim.mArmies.size(),s.receiver.FocusArmy()+1);
        for (unsigned i=0;i<sim.mArmies.size() && i<launch.match.sides.size();++i) {
            const auto& army=*sim.mArmies[i];
            // The enemy commander can be outside the local fog of war.
            auto* actor=sim.mEntities->Find(EntId{i<<20});
            auto* unit=actor?actor->AsUnit():nullptr;
            std::printf("Restart army %s %u %s %s %d %s\n",phase,i+1,
                        army.mConstant.mArmyName.c_str(),launch.match.sides[i].personality.empty()?"human":"ai",
                        army.mVariable.mFaction+1,unit && unit->GetUnitBlueprint()?
                        unit->GetUnitBlueprint()->mBlueprintId.c_str():"-");
        }
    };
    if (checkStartup && checkPhase) {
        Require(!slot.Loaded() && !IsWindowVisible(window->window) && sim.mTick==10 &&
                sim.mTick==s.receiver.tick && !sim.mStopped,"Restarted PC session");
        reportRoster("fresh");
        p.Render(true,(std::string(output)+".restart.png").c_str());
        std::printf("PC restart %s tick %d manager %d\n",launch.match.id.c_str(),sim.mTick,
                    int(bool(s.launch.manager)));
        if (!mission && !s.launch.manager && sim.mArmies.size()==2 &&
            launch.match.Option("Victory")=="demoralization") {
            // The direct PC map path has no lobby results view to flush the
            // stopped frame. Exercise the real player clock after restart.
            Require(!p.results && !s.receiver.stopped,"Direct restart result owner");
            stockskirmish::Script(sim.mLua,
                "ArmyBrains[2]:GetListOfUnits(categories.COMMAND,false)[1]:Kill()");
            while (sim.mTick<280 && !sim.mStopped) p.Beat();
            Require(sim.mStopped && sim.mOthersEjected && s.receiver.stopped &&
                    sim.mTick==s.receiver.tick && client.beat==unsigned(sim.mTick+1),
                    "Direct skirmish stop frame");
            auto before=client.beat;
            p.Beat();
            Require(client.beat==before,"Duplicate direct skirmish stop frame");
            std::printf("PC final frame tick %d beats %u\n",sim.mTick,client.beat);
        }
    }
    else if (checkStartup && slot.Loaded()) {
        Require(!IsWindowVisible(window->window) && sim.mTick==s.receiver.tick,
                "Private PC restore and first player frame");
        reportRoster("loaded");
        if (!mission) {
            auto& cam=p.v.controller;
            std::printf("Restored camera %.6f %.6f %.6f %.6f %zu\n",cam.Focus().x,cam.Focus().z,
                        cam.Distance(),cam.TargetDistance(),s.view.selected.size());
            const auto& area=s.sim.mMap->PlayableArea();
            const float expected=std::max(1.1f*(area.x1-area.x0)*1.1f,float(area.y1-area.y0));
            Require(std::abs(cam.Distance()-expected)<.01f &&
                    std::abs(cam.TargetDistance()-expected)<.01f && s.view.selected.empty(),
                    "Restored map overview before avatar zoom");
        }
        p.Render(true,output);
        if (!mission) {
            const auto restoredTick=sim.mTick;
            for (int i=0;i<10;++i) p.panels.Advance(.1f,false);
            if (p.panels.ranges.strategic.Requested() && p.panels.ranges.strategic.Active() &&
                p.v.controller.Distance()>=StrategicSettings::zoomLowerBound)
                Require(p.panels.strategic.scene.Shown(),"Restored strategic overlay");
            p.CapturePanel(".restored_view.png");
            Require(sim.mTick==restoredTick,"Restored view advanced the simulation");
        }
        std::printf("PC restore %s tick %d manager %d\n",launch.match.id.c_str(),sim.mTick,
                    int(bool(s.launch.manager)));
        p.PanelClick("menu");
        p.PanelClick("b_restart");
        Require(p.panels.hud.ConfirmingExit(),"PC saved restart confirmation");
        p.PanelClick("b_1_2");
        Require(p.panels.files.change.kind==SessionChange::Kind::Restart,"Restart loaded PC game");
        ++checkPhase;
    }
    else if (checkCampaignFiles) p.CheckCampaignFiles(slot);
    else if (mission && checkTutorial && mission->menu.campaign!="SC2_CA_U01") CheckTutorial(p,completeTutorial);
    else if (mission && exercise) {
        if (checkStartup) {
            Require(slot.ScriptCampaign() && !s.launch.manager,"PC operation uses the scripted launch");
            stockskirmish::Script(s.L,"assert(not SessionIsCampaign() and not SessionIsReplay())");
        }
        p.CheckCampaign();
    }
    else if (mission) p.Play();
    else if (checkOpening) p.CheckOpening();
    else if (checkClock) p.CheckClock();
    else if (checkOutcome) p.CheckOutcome(checkOutcome>0);
    else if (menuCheck.enabled) {
        Require(recording.Recording()!=slot.Loaded(),"Menu recording ownership");
        stockskirmish::Script(s.L,slot.Loaded()?"assert(not SessionIsBeingRecorded())":
                                                   "assert(SessionIsBeingRecorded())");
        Require(retained,"Menu options owner");
        menuCheck.Run(p,slot,retained->options);
    }
    else if (checkGantry) p.construction.Gantry();
    else if (checkController) {
        CheckPlayerBindings(p);
        CheckController(p);
        CheckSplitViews(p);
        CheckChatKeys(p);
        CheckAttackPaint(p);
    }
    else if (checkCombatAudio) PlayerAudio::CombatCheck(p.s.L);
    else if (checkTeam) team.Verify(p);
    else if (checkFiles) p.CheckFiles(slot);
    else if (checkPack.map) {
        stockdlc::CheckWorld(s,checkPack.enabled);
        CheckMap(p,launch,output);
        stockdlc::Exercise(p,checkPack.enabled,checkDLCUnlock);
    }
    else if (launch.inspect) CheckMap(p,launch,output,checkStartup);
    else if (exercise) p.Exercise();
    else p.Play();
    if (checkDisplay && !checkPhase) {
        const int tick=sim.mTick;
        const auto before=s.receiver.FindUnit({0});
        const auto count=s.view.selected.size();
        Require(count && s.driver.mSelection.Contains(0) && p.panels.hud.MapVisible() &&
                p.panels.map.IconCount(),"Commander and minimap before reset");
        Snapshot a,b;
        p.elapsed=0;
        p.Render(true,nullptr,&a);
        window->ExerciseReset();
        p.Render(true,nullptr,&b);
        Require(sim.mTick==tick && s.receiver.FindUnit({0})==before && before &&
                s.view.selected.size()==count && s.driver.mSelection.Contains(0) && !sim.mStopped &&
                !window->quit && p.panels.hud.MapVisible() && p.panels.map.IconCount(),"Session after reset");
        Require(a.size()==width*height && a.size()==b.size(),"Same display geometry after reset");
        unsigned same=0;
        for (size_t i=0;i<a.size();++i) same+=a[i]==b[i];
        std::printf("Display restored tick %d same pixels %u of %zu\n",tick,same,a.size());
        // MSAA edge samples can vary even on successive draws of one tick.
        // Render(true) also checks every presented RGB value against its scene.
        Require(same>=a.size()*995/1000,"Unexpected change after display reset");
        p.Key(VK_TAB);
        Require(p.panels.research->Open(),"Research controls after display reset");
        p.Key(VK_TAB);
        Require(!p.panels.research->Open() && !window->quit,"Return to world after display reset");
        Require(s.driver.mSelection.Contains(0),"Selection before PC resize notification");
        p.NotifyResize();
        Require(s.view.selected.empty() && !s.driver.mSelection.Contains(0) && s.sim.mTick==tick &&
                !lua_gettop(s.L),"PC uimain clears selection on resize");
        std::puts("PC resize notification cleared the selection");
    }
    if (checkStartup && !checkPhase && !checkOpening) {
        if (!slot.Save("Command.sav",s)) throw std::runtime_error(slot.LastError());
        std::printf("PC saved %s tick %d\n",launch.match.id.c_str(),sim.mTick);
    }
    nextSession=p.panels.TakeChange();
    if (slot.Loaded() && retained && nextSession.kind==SessionChange::Kind::Restart) {
        // A restore has no pending lobby launch. Only a menu campaign owns
        // the difficulty and movie settings needed to build an operation.
        if (campaign && !slot.ScriptCampaign()) {
            const auto& game=slot.Manager().mGame;
            nextSession={SessionChange::Kind::Campaign,game.mUnknown48,int(game.mUnknown158),bool(game.mUnknown15C)};
        } else {
            // As in SessionRestartData::Capture, retain the loaded command
            // source separately. LaunchInfoLoad::Restart returns mOriginal.
            Require(client.launch && client.launch->mCommandSources.size()==1,"Saved local command source");
            auto& restart=retained->restart;
            restart={};
            restart.name=stocksave::detail::Field(LuaDecode(client.launch->mScenarioInfo,s.L),"map");
            restart.info=client.launch->Restart();
            restart.sources=client.launch->mCommandSources;
            restart.localIndex=0;
            restart.manager=slot.SkirmishManager();
        }
    }
    if (checkTeam && team.index<team.times.size())
        nextSession={SessionChange::Kind::Load,team.File(team.index)};
    client.onFrame={};
}
} // namespace stockplay

// The packaged Windows entry point selects the installation and profile before
// calling this same player. Standalone developer checks keep their console.
#ifdef SC2_BIN_PREVIEW
int RunSC2Player(int argc,char** argv) {
#else
int main(int argc,char** argv) {
#endif
    using namespace stockplay;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    PCGameFiles gameFiles;
    try {
        gameFiles.Open(argc,argv);
    } catch (const std::exception& error) {
        std::fprintf(stderr,"Game data error %s\n",error.what());
        return 2;
    }
    if (argc<4) return 2;
    std::string mode=argv[3];
    checkController=mode=="--test-controller";
    checkClock=mode=="--test-skirmish-clock";
    checkOutcome=mode=="--test-skirmish-victory"?1:mode=="--test-skirmish-defeat"?-1:0;
    checkGantry=mode=="--test-gantry";
    checkCombatAudio=mode=="--test-combat-audio";
    const bool fixed=checkGantry || checkController || checkCombatAudio ||
                     mode=="--exercise" || mode=="--exercise-ai";
    const bool testLobby=mode=="--test-lobby" || mode=="--test-team" || mode=="--test-solo";
    const bool packFiles=mode=="--test-dlc-files";
    menuCheck.enabled=mode=="--test-frontend-files" || packFiles;
    if (packFiles) checkPack={"sc2_d1_001",true,true};
    int testFaction=mode=="--test-frontend-cybran"?2:mode=="--test-frontend-illuminate"?3:1;
    checkDLCUnlock=mode=="--test-dlc-unlock";
    if (checkDLCUnlock || mode=="--test-dlc" || mode=="--test-dlc-off" || mode=="--test-dlc-missing") {
        if (argc!=7 || !gameFiles.files || std::strlen(argv[5])!=1 ||
            argv[5][0]<'1' || argv[5][0]>'3' || !PCStartup::MapName(argv[6])) return 2;
        testFaction=argv[5][0]-'0';
        checkPack={argv[6],mode!="--test-dlc-missing",checkDLCUnlock || mode=="--test-dlc"};
    }
    completeTutorial=mode=="--test-tutorial-full";
    escapeMovie=mode=="--test-campaign-escape" || completeTutorial;
    const bool testSplash=mode=="--test-splash";
    const bool testResize=mode=="--test-resize";
    const bool testDisplay=mode=="--test-display" || testResize;
    checkDisplay=testDisplay;
    const bool titleImport=mode=="--test-skirmish-import";
    checkOpening=mode=="--test-skirmish-opening";
    checkStartup=titleImport || mode=="--test-startup" || ((checkOpening || testDisplay) && argc>5);
    const bool testProfile=mode=="--test-profile";
    const bool profileWave=mode=="--test-profile-wave";
    checkWave=mode=="--test-campaign-wave" || profileWave;
    checkCombat=mode=="--test-campaign-combat" || checkWave;
    checkCampaignImport=mode=="--test-campaign-import";
    checkCampaignFiles=checkCampaignImport || mode=="--test-campaign-files";
    checkCampaignDefeat=mode=="--test-campaign-defeat";
    if (checkCampaignFiles) {
        auto id=std::to_string(GetCurrentProcessId())+".sav";
        campaignFiles={"First_"+id,"Later_"+id};
    }
    checkTutorial=mode=="--test-tutorial" || completeTutorial;
    const int campaignMode=checkTutorial?4:mode=="--test-campaign" || checkCampaignFiles ||
                           checkCombat || checkCampaignDefeat?1:
                           mode=="--test-campaign-intro" || escapeMovie?2:0;
    const bool testReplay=mode=="--test-replay-menu" || mode=="--test-dlc-replay";
    if (mode=="--test-dlc-replay") checkPack={nullptr,true,true};
    const bool testFrontend=checkStartup || checkOpening || testSplash || testProfile || testDisplay || testReplay ||
                            campaignMode || checkOutcome || checkClock || menuCheck.enabled || mode=="--test-frontend" ||
                            checkPack.map || testFaction!=1;
    const bool frontend=testFrontend || mode=="--frontend";
    const bool setup=testLobby || mode=="--lobby";
    checkFiles=mode=="--check-load";
    team.preplayed=mode=="--check-team-prior";
    team.reopen=team.preplayed || mode=="--check-team-reopen";
    checkTeam=team.reopen || mode=="--check-team-load";
    exercise=fixed || testFrontend || testLobby || checkFiles || checkTeam;
    ai=checkTeam || checkCombatAudio || mode=="--ai" || mode=="--exercise-ai";
    try {
        Window::ReadSize(argc,argv);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Invalid display request %s\n",e.what());
        return 2;
    }
    if (checkCampaignImport && argc==6) {
        std::string id=argv[5];
        if (id.size()!=10 || id.compare(0,7,"SC2_CA_") ||
            (id[7]!='U' && id[7]!='I' && id[7]!='C') || id[8]!='0' || id[9]<'1' || id[9]>'6') return 2;
        expectedCampaign=id;
    } else if ((exercise && (titleImport?argc!=5:checkStartup?argc<6:(!checkPack.map || packFiles) && argc>5)) ||
               (mode=="--lobby" && argc!=4)) return 2;
    if (argc>=5 && exercise) output=argv[4];
    // The system clock starts with the application, before loading, movies
    // or a camera's first switch back from simulation time.
    (void)Moho::GameTimer();
    try {
        if (!fixed && !setup && !frontend && !checkFiles && !checkTeam) launch.Read(argc,argv,ai,output);
        exercise=exercise || launch.inspect;
        BindScreenshots();
#ifdef SC2_USE_STEAM_DLC
        SteamAppsSession steam;
#endif
        SteamMapPacks packs;
        if (gameFiles.files && frontend) {
#ifdef SC2_USE_STEAM_DLC
            packs=steam.Open(gameFiles.data);
#else
            packs=SteamMapPacks::FromArchives(gameFiles.data);
#endif
            std::printf("Skirmish map packs 4 %d 5 %d\n",int(packs.Contains(4)),int(packs.Contains(5)));
        }
        // Read the same preferences and Lua defaults as the title. The
        // device outlives the menu even though we create its window second.
        MenuPreferences profile(argv[1],mode=="--frontend" || profileWave || testDisplay);
        std::optional<Window> display;
        PlayerAudio audio(argv[1],exercise);
        bool opening=mode=="--frontend" || (checkStartup && !titleImport);
        std::unique_ptr<MenuLaunchState> menu;
        if (opening || testDisplay) menu=std::make_unique<MenuLaunchState>(argv[1],argv[2],profile,packs);
        // Only a profile-backed launch restores the desktop rectangle.
        // Isolated startup fixtures keep their requested capture geometry.
        auto* prefs=menu && (mode=="--frontend" || testDisplay)?&menu->context.prefs:nullptr;
        auto& host=display.emplace(!exercise,menu?menu->context.L:nullptr,prefs);
        host.onMinimize=PlayerAudio::Minimized;
        window=&host;
        if (testDisplay) {
            Require(!IsWindowVisible(host.window) && output,"Hidden display check");
            D3DPRESENT_PARAMETERS params{};
            Require(host.ReadPresentation(params) && params.Windowed,"Windowed PC presentation");
            std::printf("Physical swap interval %u samples %u quality %lu\n",
                        unsigned(params.PresentationInterval),unsigned(params.MultiSampleType),
                        static_cast<unsigned long>(params.MultiSampleQuality));
            for (const auto& mode:host.renderer.GetContext().GetHead(0).samples)
                std::printf("Supported sampling %u\n",unsigned((mode.type<<5)|mode.quality));
            if (!checkStartup) {
                FrontendWindow screens(host,*menu,output);
                screens.Open(true);
                screens.Tick(1.f/60);
                if (testResize) {
                    screens.CheckResize();
                    profile.Flush();
                    return 0;
                }
                screens.Draw(".title_before.png");
                host.ExerciseReset();
                screens.Draw(".title_reset.png");
                screens.background.TestFrames(3);
                screens.Tick(1.f/60);
                screens.Draw(".display.png");
                auto& movie=*screens.background.control->player;
                Require(movie.IsLoaded() && movie.Plane(0) && movie.Plane(1) && movie.Plane(2) &&
                        screens.background.draws==3,"Title movie after display reset");
                std::puts("Title movie resumed after reset");
                Require(SetWindowPos(host.window,nullptr,58,42,0,0,
                                     SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOZORDER)!=0,"Hidden window move");
                host.Poll();
                Require(!IsWindowVisible(host.window) && prefs->ReadInt("Windows.Main.x",-1)==58 &&
                        prefs->ReadInt("Windows.Main.y",-1)==42,"Store window position");
                profile.Flush();
                std::puts("Stored window position 58 42");
                return 0;
            }
        }
        if (profileWave || testProfile)
            Require(!std::filesystem::exists("x64-profile") && !IsWindowVisible(host.window),
                    "Profile checks require a fresh working directory");
        if (testProfile) {
            for (bool read:{false,true}) {
                MenuPreferences stored(argv[1],true);
                {
                    MenuLaunchState title(argv[1],argv[2],stored,packs);
                    FrontendWindow screens(host,title,output);
                    screens.ExerciseProfile(read);
                }
                stored.Flush();
                host.events.clear();
            }
            return 0;
        }
        if (testSplash) {
            MenuLaunchState title(argv[1],argv[2],profile);
            FrontendWindow screens(host,title,output);
            ExerciseSplash(screens);
            return 0;
        }
        std::string loadFile;
        std::unique_ptr<SavedGameLaunch> preparedLoad;
        std::unique_ptr<LocalReplay> replay;
        host.returnToMenu=frontend;
        auto showMenu=[&]() {
            if (!opening) menu.reset();
            host.events.clear();
            if (!menu) {
                menu=std::make_unique<MenuLaunchState>(argv[1],argv[2],profile,packs);
                // Returning from a game recreates the title UI, but the
                // process options still apply. Don't launch the map again.
                if (mode=="--frontend") menu->context.command=CommandLine(argc-3,argv+3);
            }
            {
                // ShowKeyBindings (0xc63810) checks the last pause menu
                // request. A new match resets that flag in 0xbe1b20.
                menu->options.host.bindingsBlocked=nextSession.pauseRequested;
                FrontendWindow screens(host,*menu,output);
                bool direct=false;
                if (opening) {
                    opening=false;
                    int first=checkStartup?4:3;
                    direct=menu->startup.Begin(argc-first,argv+first,screens.load,menu->SkirmishDLC());
                    if (checkStartup && !direct) throw std::runtime_error(menu->startup.message.empty()?
                            "No direct PC launch":menu->startup.message);
                    if (!direct && !SplashWindow(screens).Run()) {
                        profile.Flush();
                        return false;
                    }
                }
                int operation=(testReplay || campaignMode) && nextSession.kind==SessionChange::Kind::Lobby?-1:campaignMode;
                if (direct) {
                    if (menu->context.launches.Pending()) menu->Prepare(launch,ai);
                    launch.inspect=checkStartup;
                } else if (nextSession.kind==SessionChange::Kind::Campaign) {
                    screens.ContinueCampaign(launch,ai,nextSession.file,nextSession.difficulty,nextSession.skipNIS,
                                              testFrontend);
                } else if (titleImport) {
                    if (!screens.Run(launch,ai,true,"PC skirmish.SC2SkirmishSaveGame")) return false;
                } else if (checkCampaignImport) {
                    if (!screens.Run(launch,ai,true,"PC mission.SC2SaveGame",1,checkPhase?3:2)) return false;
                } else if (checkCampaignFiles && nextSession.kind==SessionChange::Kind::Lobby) {
                    Require(checkPhase==2 || checkPhase==3,"Return to campaign files");
                    if (!screens.Run(launch,ai,true,campaignFiles[checkPhase-2],1,int(checkPhase))) return false;
                } else if (!screens.Run(launch,ai,testFrontend,menuCheck.saved,testFaction,operation,testReplay,checkPack)) {
                    profile.Flush();
                    return false;
                }
                loadFile=std::move(screens.load.file);
                preparedLoad=std::move(screens.load.prepared);
                replay=std::move(screens.load.replay);
            }
            profile.Flush();
            return true;
        };
        if (frontend && !showMenu()) return testFrontend?1:0;
        if (checkCampaignImport) {
            Require(menu && !menu->pending && preparedLoad && loadFile=="PC mission.SC2SaveGame" &&
                    preparedLoad->mName=="/maps/"+expectedCampaign+"/"+expectedCampaign+".scmap",
                    "Initial campaign checkpoint");
        } else if (campaignMode) {
            Require(menu && menu->campaign==(checkTutorial?"SC2_CA_TUT_01":"SC2_CA_U01") &&
                    menu->pending,"Initial campaign operation");
        }
        if (setup && !Setup(host,launch,ai,argv[1],argv[2],output,testLobby,mode)) return 0;
        UI_RegisterActionType();
        UserUnit::RegisterReflection();
        if (checkFiles) {
            launch.match.id="sc2_mp_002";
            launch.match.sides[0].faction=2;
            launch.match.sides[0].army="ARMY_3";
            launch.match.sides[1].faction=3;
            launch.match.sides[1].army="ARMY_6";
            launch.start=3;
            launch.enemyStart=6;
            ai=true;
        }
        if (checkTeam) {
            if (!team.reopen || team.preplayed) {
                int rc=team.Create(argv[1]);
                if (rc) return rc;
            }
            loadFile=team.File(0);
        }
        do {
            nextSession={};
            host.events.clear();
            CDiskWatchHost watch;
            D3DResourceCalls calls;
            calls.watch=&watch;
            calls.resources=&ResourceManager::Get();
            calls.read=DISK_CopyFile;
            // SimObjectives sets a strategic underlay through the simulation's
            // resource host, before the HUD creates its own icon atlas.
            BATCHTEXTURE_RegisterReflection();
            SBatchTextureDataFactory underlays(calls.resources,{DISK_ReadFile});
            CD3DDeviceResources resources(calls);
            device=&resources;
            const auto* choice=fixed?nullptr:&launch.match;
            std::unique_ptr<MatchLoading> loading;
            if (menu) {
                std::string capture;
                if (testFrontend && output) {
                    capture=output;
                    if (checkCampaignFiles && checkPhase) capture+=".phase"+std::to_string(checkPhase);
                    else if (!loadFile.empty()) capture+=".resume";
                    else if (menu->entered) capture+=".restart";
                    else if (checkWave && menu->campaign=="SC2_CA_U02") capture+=".next";
                    else if (completeTutorial && menu->campaign=="SC2_CA_TUT_02") capture+=".second";
                    else if (completeTutorial && menu->campaign=="SC2_CA_U01") capture+=".prime";
                }
                menu->Remount(argv[1],argv[2]);
                loading=std::make_unique<MatchLoading>(host,menu->dialog,menu->textures);
                loading->Open(testFrontend,capture.empty()?nullptr:capture.c_str());
            }
            bool mission=menu && (loadFile.empty()?!menu->campaign.empty():
                                   LocalSaveSlots::Inspect(loadFile)==LocalSaveSlots::Kind::Campaign);
            std::unique_ptr<CampaignServices> services;
            auto* pending=menu && !replay && loadFile.empty()?menu->pending.get():nullptr;
            if ((checkOutcome || checkClock) && pending) pending->mFlag24=false;
            if (checkCampaignDefeat && pending) {
                Require(pending->mInfo && pending->mInfo->AsNew(),"New campaign test seed");
                pending->mInfo->AsNew()->mRandomSeed=73531;
                std::puts("Campaign defeat seed 73531");
            }
            const bool record=MatchRecording::Eligible(pending);
            // Take the profile setting once, before boot consumes the
            // launch. Manual and automatic copies use the same extension.
            MatchRecording recording(pending,nullptr,record && menu->SkirmishDLC());
            auto play=[&](Sim& sim,freshproduction::LocalClient& client,stocksave::Session& slot) {
                Observe(sim,client,slot,loading,services.get(),recording,menu.get());
            };
            stockskirmish::Loading progress;
            if (loading) progress.wait=[&](unsigned ms) { if (loading) loading->Wait(ms); };
            if (mission) {
                services=std::make_unique<CampaignServices>(*menu,testFrontend);
                progress.groups=&menu->dialog.groups;
                progress.mountMission=[&] {
                    if (!gameFiles.files) for (auto* name:{"projectiles.scd","effects.scd"}) {
                        auto path=std::string(argv[1])+"/"+name;
                        DISK_GetFileSystem()->AddSearchPath(path.c_str(),"/",false);
                    }
                    menu->Movies(argv[1]);
                };
            }
            int rc;
            if (replay) {
                auto watch=[&](Sim& sim,freshproduction::LocalClient& client,stockreplay::Playback& stream) {
                    ObserveReplay(sim,client,stream,loading,menu.get());
                };
                rc=stockreplay::Run(*replay,watch,argv[1],argv[2],device,progress);
                replay.reset();
            } else {
                rc=stocksave::Run(ai,play,argv[1],argv[2],device,
                                  loadFile.empty()?nullptr:loadFile.c_str(),choice,{},
                                  menu?menu->pending.get():nullptr,progress,
                                  std::move(preparedLoad));
            }
            services.reset();
            profile.Flush();
            device=nullptr;
            if (rc) return rc;
            if (record) {
                // Boot consumes the launch. The last complete beat remains
                // available after the decoder and simulation shut down.
                bool finished=recording.Finish();
                menu->restart.createReplay=pending->mFlag24;
                if (!finished) std::printf("Replay incomplete %s\n",recording.LastError().c_str());
                if (finished && recording.Beats() && (!exercise || menuCheck.enabled)) {
                    auto name=recording.SaveLast();
                    if (name.empty()) std::printf("Replay save failed %s\n",recording.LastError().c_str());
                    else std::printf("Recorded %s beats %u\n",name.c_str(),recording.Beats());
                    if (menuCheck.enabled) {
                        LocalReplay saved;
                        Require(LocalReplaySlots::Matches(name,checkPack.enabled) && saved.Open(name) &&
                                saved.beats==recording.Beats() &&
                                saved.header.mName==pending->mName && saved.header.mInfo &&
                                saved.header.mInfo->mTeamInfo.size()==2 &&
                                saved.header.mInfo->mRandomSeed==pending->mInfo->AsNew()->mRandomSeed,
                                "Recorded menu replay header and stream");
                    }
                }
            }
            if (menu) {
                menu->pending.reset();
                if (nextSession.kind==SessionChange::Kind::Restart && !host.quit) {
                    Require(menu->restart.Begin(menu->context.launches),"Restart menu session");
                    menu->Prepare(launch,ai);
                }
            }
            loadFile=nextSession.kind==SessionChange::Kind::Load?nextSession.file:std::string{};
            preparedLoad=std::move(nextSession.prepared);
            if (nextSession.kind==SessionChange::Kind::Campaign && !host.quit) {
                if (!showMenu()) return testFrontend?1:0;
            } else if (nextSession.kind==SessionChange::Kind::Lobby && !host.quit) {
                if (checkStartup) return 0;
                if (!showMenu()) return testFrontend?1:0;
                if (profileWave) {
                    menu.reset();
                    host.events.clear();
                    std::puts("Reopening local campaign profile");
                    MenuPreferences saved(argv[1],true);
                    MenuLaunchState title(argv[1],argv[2],saved);
                    FrontendWindow screens(host,title,output);
                    screens.ExerciseProgress();
                }
                if (testReplay || (campaignMode && !checkCampaignFiles)) return 0;
            }
        } while (nextSession && !host.quit);
        if (checkTeam) Require(team.index==team.times.size(),"Incomplete team save checks");
        if (checkFiles) Require(checkPhase==3,"Missing save transitions");
        if (checkCampaignFiles) Require(checkPhase==(checkCampaignImport?2u:5u),"Missing campaign transitions");
        if (checkCampaignDefeat) Require(checkPhase==2,"Incomplete campaign retry");
        if (menuCheck.enabled) Require(menuCheck.phase==3,"Missing menu game transitions");
        return 0;
    } catch (const MatchLoading::Closed&) {
        return testFrontend?1:0;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Skirmish window failed at %s\n",e.what());
        return 1;
    }
}
