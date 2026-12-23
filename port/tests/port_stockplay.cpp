// Developer play window driven by the stock map, scripts, player frames
// and local command stream. Window creation is hidden unless explicitly requested.
#include "stock_production_check.h"
#include "stock_cursor.h"
#include "stock_map_check.h"
#include "stock_play_frontend.h"
#include "stock_play_campaign.h"
#include "stock_play_replay.h"
#include "stock_play_end.h"
#include "stock_play_record.h"
#include "stock_play_controller.h"
#include "stock_play_controller_fixture.h"
#include "../src/moho/SimulationTime.h"
#include "../src/moho/GameTime.h"
#include "../src/moho/UserPanel.h"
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
#include "../src/moho/SceneShadows.h"
#include "../src/moho/SceneWater.h"
#include "../src/moho/SceneLights.h"
#include "../src/moho/SkyDome.h"
#include "gpg/PipelineState.h"
#include "../src/moho/DoScript.h"
#include "../src/moho/GameColors.h"
#include <chrono>
#include "stock_team_save.h"
#include "../src/moho/AbilityBlueprint.h"

namespace stockplay {
Window* window=nullptr;
CD3DDeviceResources* device=nullptr;
Launch launch;
bool exercise=false,ai=false,escapeMovie=false,checkCombat=false,checkWave=false;
const char* output=nullptr;
SessionChange nextSession;
bool checkFiles=false,checkTeam=false,checkCampaignFiles=false,checkController=false;
std::array<std::string,2> campaignFiles;
TeamSaveCheck team;
unsigned checkPhase=0;
int checkOutcome=0;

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
    UIConsole::Session consoleSession{UIConsole::Get(),s.sim,s.view,
        [this](const UserEntity& entity) { return v.scene.LookupMesh(entity); }};
    Controls controls;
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
    double accumulator=0;
    float fraction=1,elapsed=0;
    unsigned draws=0,worldIcons=0,worldResources=0;
    ProductionCheck<Player> construction{*this};

    Player(Window& w,stockworld::Session& session,stocksave::Session* slot,CampaignPlayer* campaign=nullptr,
           stockreplay::Playback* playback=nullptr,MenuLaunchState* retained=nullptr,
           MatchRecording* recording=nullptr)
        :host(w),s(session),mission(campaign),v(s,host.renderer,*device,[this](const gpg::Bdf& file) {
             Require(fog.ReadInfo(file),"Visibility settings");
             Require(sky.ReadInfo(file),"Map sky");
         },launch.match.id,&post),controls{host,s,v},hud(v.library) {
        v.frame.width=width;
        v.frame.height=height;
        sky.SetBounds(*v.world.map);
        Require(shadows.Initialize(v.directory,2),"Shadow settings");
        Require(water.Initialize(v.directory,3),"Water settings");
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
        if (mission) mission->controls=&controls;
        else soundClock.emplace(s.groups,s.orders);
        if (playback) replay=std::make_unique<ReplayPlayer>(s,*playback,panels);
        if (retained && slot && !mission && (slot->Loaded()?bool(slot->SkirmishManager()):bool(retained->pending)))
            results=std::make_unique<PlayerResults>(panels,*retained,*slot,recording);
        s.Prepare("",[this](const SimFrame& f) {
            if (replay) replay->watch.Observe(f);
            if (!mission && exercise) sounds.Tick();
            feedback.tick=f.mTick;
            // The initial frames precede WorldCamera registration in BindKeys.
            if (!s.frameServices.cameras) v.controller.shake.Apply(f);
            Require(effects.Apply(f),"Particle updates");
            Require(decals.Good(),"Map decal geometry");
        },mission?&mission->setup:nullptr,[this](lua_State* L) {
            panels.production.layers.InitializeSkirmish(L);
            if (results) ResultNotice::Prepare(L);
            sounds.Install(L,false,exercise);
        });
        controls.BindKeys();
        s.frameServices.cameras=&CameraList::Get();
        user=mission ? mission->units.panel : std::make_shared<UserPanel>(s.L,s.orders);
        // UserPanel installs its session wall clock. Keep the hidden movie
        // and dialogue checks on a single reproducible simulation clock.
        if ((mission && mission->test) || exercise)
            stockskirmish::Script(s.L,"function CurrentTime() return GetGameTimeSeconds() end");
        if (!pointer.Attach(s.widget,s.input,s.world,s.services,s.cursorState,stockcursor::setup,&s.orders))
            throw std::runtime_error(pointer.Error());
        if (mission) v.SyncCamera();
        else v.Focus(s.initialFocus.x,s.initialFocus.z,55);
        user->AttachUnits();
        s.receiver.localArmy=s.view.army;
        panels.Bind(slot,mission?mission->layers.frame.get():nullptr,retained?&retained->options:nullptr);
        if (replay) replay->Bind();
        if (mission) {
            auto next=controls.intercept;
            controls.intercept=[this,next](Window::Input event) {
                return mission->Input(event,panels.Modal()) || (next && next(event));
            };
        }
        if (!replay) {
            if (checkController) padFixture=std::make_unique<ControllerFixture>();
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
        if (results) results->Bind();
        if (slot) slot->Restore(s);
        v.Prepare();
    }

    ~Player() {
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
        Require(hud.DrawSelection(camera,s.receiver,s.orders,fraction,elapsed),"Selection markers");
        feedback.Draw(hud.Primitives(),camera.matrices.view,camera.matrices.projection);
        lights.Bind(v.library);
        v.scene.Blended(camera,targets);
        Require(placement.Draw(camera,targets),"Building preview");
        Require(orders.DrawModels(targets),"Queued building models");
        Require(effects.Draw(camera,false,fraction),"View effects");
    }
    void DrawWorldIndicators(const draw::Camera& camera) {
        Require(hud.DrawResources(camera,*s.sim.mResources,*s.sim.mMap,elapsed),"Resource markers");
        Require(hud.DrawIcons(s.receiver,s.orders,{camera,v.controller.Focus(),s.view.army,
                    fraction,false,v.controller.Distance(),v.controller.MaxDistance(),{}}),"Strategic icons");
        Require(hud.DrawBars(s.receiver,s.orders,{camera,v.controller.Focus(),0,fraction,false,false}),
                "Health bars");
        Require(hud.DrawProjectiles(s.receiver,s.orders,camera,v.controller.Distance(),fraction,elapsed),
                "Projectile icons");
        Require(hud.DrawProjectileArcs(s.receiver,camera,fraction),"Projectile arcs");
        Require(orders.Draw(camera),"Queued orders");
        Require(placement.DrawBox(s.input,camera),"Selection box");
        worldIcons=hud.IconCount();
        worldResources=hud.ResourceCount();
    }
    void Overlays(const draw::Camera& camera) {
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
            Require(pointer.Draw(camera,{float(controls.x),float(controls.y)}),"Result cursor");
        } else DrawHud(camera);
        r.EndScene();
        r.GetPipelineState()->ClearTextures();
        r.SetOutput(previous);
        r.SetViewport(viewport);
    }
    bool ShowingResults() const { return results && results->Visible(); }
    void DrawHud(const draw::Camera& camera) {
        if (!mission || (!mission->nis && !mission->movie.Active())) {
            DrawWorldIndicators(camera);
        }
        if (!mission || (!mission->inactive && !mission->movie.Active()) ||
            panels.hud.MenuVisible() || panels.options.Visible())
            panels.Draw(hud,fog,fraction,elapsed,controller.Focused());
        if (replay) replay->Draw(hud.Primitives());
        else controller.Draw(hud.Primitives());
        if (mission) mission->Draw(hud.Primitives());
        if (results) results->Draw(hud.Primitives(),elapsed);
        if (!controller.Focused() && (!mission || (!mission->movie.Active() && !mission->nis)))
            Require(pointer.Draw(camera,{float(controls.x),float(controls.y)}),"Player cursor");
    }
    void Beat() {
        if (s.sim.mStopped || ShowingResults()) return;
        SIM_Control(s.sim).mCameras={s.camera};
        s.client.Advance();
        if (results) results->Beat();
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
        } else if (!ShowingResults() && !controls.paused && !panels.Warning() && !s.sim.mStopped &&
                   !(mission && (mission->movie.Active() ||
            mission->results.paused || mission->dialog.IsOpen()))) {
            accumulator+=dt*GameSpeedMultiplier(s.client.clients.GameSpeed());
            while (accumulator>=.1) { Beat();accumulator-=.1; }
            fraction=float(accumulator*10);
        }
        if (s.sim.mStopped) fraction=1;
        elapsed=float(dt);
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
        v.controller.RefreshView(mission && mission->nis,&visual);
        v.SyncCamera();
        bool worldInput=controller.Advance(panels.Over() || (replay && replay->Over()),locked,elapsed);
        if (!pointer.Advance(elapsed,worldInput)) throw std::runtime_error(pointer.Error());
    }
    void Render(bool check=false,const char* file=nullptr) {
        UserMeshSight sight{s.receiver.Player(),s.receiver.FocusArmy(),s.receiver.localArmy,
                            s.receiver.fogOfWar};
        CUserSoundManagerImpl::Get().Update(sight,fraction);
        if (!mission && !exercise) sounds.Tick();
        if (!exercise || replay)
            PlayerAudio::Pump(mission?"campaign":replay?"replay":"match",elapsed);
        icons.Prepare(s.receiver);
        lights.Prepare(s.receiver,s.camera,fraction);
        markers.Prepare(feedback,ResourceManager::Get(),s.camera,s.receiver.tick,fraction);
        v.Prepare(fraction,check,lights.Lights(),&markers);
        Require(shadows.Prepare(s.receiver,ResourceManager::Get(),v.controller,fraction,
                                *v.world.environment),"Shadow casters");
        Require(water.Prepare(s.receiver,ResourceManager::Get(),s.camera,fraction,
                              *v.world.environment,*v.world.terrain),"Reflection geometry");
        auto cursor=s.cursorState.current;
        auto hover=controls.WorldHover(panels.Over() || (replay && replay->Over()),
                                       InputLocked() || controller.Focused() || panels.Warning());
        if (!controls.HasCursor(hover)) cursor.valid=false;
        placement.SetShiftDown(controls.keys[VK_SHIFT]);
        Require(placement.Prepare(s.input,s.orders,s.world,s.services,cursor,s.camera),"Preview geometry");
        draw::OrderVisibility visibility;
        visibility.local=true;
        visibility.localPause=controls.paused;
        visibility.allowFocusChange=s.input.selection.allowFocusChange;
        visibility.suppressOrders=panels.Modal();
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
        Require(fog.Project(host.renderer,v.library,s.receiver,s.camera,fraction,v.frame,inputs),
                "Vision mask");
        Require(shadows.Draw(inputs),"Shadow map");
        Require(water.Draw(v.gpu,*v.world.terrain,*v.world.environment,s.camera,v.frame,sky,
                           inputs,&shadows.Layout()),"Water reflection");
        v.Draw(this,inputs,lights.Lights());
        Require(decals.Good(),"Terrain decal projection");
        Require(effects.Refract(s.camera,fraction,v.target.Color(),v.target.DepthStencil()),"Refraction");
        Overlays(s.camera);
        auto& r=host.renderer;
        auto back=r.GetHeadOutput(0).colors[0];
        Require(bool(back),"Window back buffer");
        r.Stretch(v.target.Color(),back,nullptr,nullptr,false);
        if (check) {
            auto expected=Readback(r,v.target.Color(),nullptr);
            auto shown=Readback(r,back,file);
            Require(shown==expected,"Window and scene differ");
        }
        r.Present(0);
        ++draws;
    }
    void Caption() {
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
        std::snprintf(line,sizeof(line),"Supreme Commander 2  |  x64 test  |  %s  |  %s  |  tick %d"
                      "  |  %zu selected  |  %s  |  Home  Center    Pause  Pause/Resume    Esc  Cancel / Menu",
                      opponent.c_str(),s.sim.mStopped?"Finished":controls.paused?"Paused":"Running",
                      s.sim.mTick,s.view.selected.size(),label.c_str());
        SetWindowTextA(host.window,line);
    }
    void Play() {
        using Clock=std::chrono::steady_clock;
        Caption();
        if (!exercise) ShowWindow(host.window,SW_SHOWNORMAL);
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
    void Click(gpg::Vector3 p,bool right=false) {
        auto pixel=s.camera.Project(p);
        int x=int(std::lround(pixel.x)),y=int(std::lround(pixel.y));
        Require(x>=0 && x<int(width) && y>=0 && y<int(height),"Test click outside viewport");
        auto pos=MAKELPARAM(x,y);
        host.Post(WM_MOUSEMOVE,0,pos);
        host.Post(right?WM_RBUTTONDOWN:WM_LBUTTONDOWN,right?MK_RBUTTON:MK_LBUTTON,pos);
        host.Post(right?WM_RBUTTONUP:WM_LBUTTONUP,0,pos);
        host.Post(WM_CAPTURECHANGED);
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
        auto destination=start+gpg::Vector3{8,0,-2};
        destination.y=s.sim.mMap->SurfaceHeight(destination.x,destination.z);
        Click(destination,true);
        auto* move=mobile->mQueue->First();
        Require(move && move->mPending && move->Type()==UNITCOMMAND_FormMove,"Tank move prediction");
        for (int i=0;i<180;++i) {
            Update(.1);
            if (!(i%20)) Render();
        }
        auto current=mobile->mPosition;
        std::printf("Tank moved to %.2f %.2f distance %.2f tick %d\n",current.x,current.z,
                    std::hypot(current.x-start.x,current.z-start.z),s.sim.mTick);
        Require(!mobile->mQueue->First() &&
                std::hypot(current.x-destination.x,current.z-destination.z)<2,"Tank move result");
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
                CapturePanel(".research.png");
                Require(tech.Open() && tech.Group()=="LAND" && before>=6,"Mission research access");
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
                Click(at);
                int assigned=0;
                for (auto& item:s.view.selected) {
                    auto* unit=dynamic_cast<UserUnit*>(item.second.Get());
                    auto* command=unit && unit->mQueue?unit->mQueue->First():nullptr;
                    if (command && command->mPending &&
                        (command->Type()==UNITCOMMAND_Move || command->Type()==UNITCOMMAND_FormMove)) ++assigned;
                }
                std::printf("Defense orders %d\n",assigned);
                Require(std::size_t(assigned)==s.view.selected.size(),"Land force move order");
                CapturePanel(".defense.png");
                formed=true;
            }
            if (second && targets.size()>=4 && invasion!=targets[3]->progress) {
                auto& goal=*targets[3];
                invasion=goal.progress;
                std::printf("Experimental attack %d %s %s\n",now,invasion.c_str(),goal.complete.c_str());
                if (invasion=="(1/2)") CapturePanel(".firstmegalith.png");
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
        Require(transition && formed && bought,"Research and second wave");
        Require(field("OpEnded") && mission->dialog.IsOpen(),"Prime Target result");
        auto click=[&](ui::Scene& panel,const char* name) {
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
        };
        click(*mission->dialog.Current(),"b_1_1");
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
                        "obj_1_label","obj_2_label","obj_3_label","obj_4_label"}) {
            auto* label=summary.scene->Find(name);
            std::printf("Summary %s %s\n",name,label?label->style.text.c_str():"?");
        }
        for (auto* name:{"op_completed","obj_1_check","obj_2_check","obj_3_check","obj_4_check"}) {
            auto* item=summary.scene->Find(name);
            Require(item && item->visible,"Missing campaign completion indicator");
        }
        std::string next;
        bool advance=summary.NextOperation(next);
        std::printf("Next operation %d %s\n",advance,next.c_str());
        Require(field("OpVictorious") && advance && next=="SC2_CA_U02","Prime Target victory");
        click(*summary.scene,"btn_nextop");
        Require(mission->results.Change(panels.files.change) &&
                panels.files.change.kind==SessionChange::Kind::Campaign,"Next campaign action");
        v.library.Verify();
    }

    void CheckCampaign() {
        Require(mission && mission->test && !IsWindowVisible(host.window),"Hidden mission window");
        if (checkWave && mission->menu.campaign=="SC2_CA_U02") {
            for (int i=0;i<3000 && !s.sim.mStopped;++i) {
                Update(.1);
                if (i%20==0) Render();
                if (mission->readyTick && !s.objectives.items.empty() && !mission->locked &&
                    !mission->inactive && s.sim.mTick>40) break;
            }
            Require(mission->Commander() && !mission->locked && !mission->inactive && !s.objectives.items.empty(),
                    "Second mission interactive");
            std::printf("Next mission player %s tick %d %s\n",mission->menu.campaign.c_str(),
                        s.sim.mTick,s.objectives.items.front()->title.c_str());
            CapturePanel(".next.png");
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
        for (int i=0;i<30000 && s.sim.mTick<8000 && !s.sim.mStopped;++i) {
            Update(.1);
            bool cinematic=mission->movie.Active();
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
                    auto& frame=*mission->layers.frame;
                    Require(mission->nis && frame.mChildren.size()>=2 &&
                            frame.mChildren.front()->mHeight.Get()>=height/10.f,"Cinematic letterbox");
                    std::printf("Campaign cinematic layers %zu top %.2f\n",frame.mChildren.size(),
                                frame.mChildren.front()->mHeight.Get());
                }
                std::printf("Campaign portrait %s %dx%d %d frames\n",p.Path().c_str(),p.movie->player->Width(),
                            p.movie->player->Height(),p.movie->player->GetNumFrames());
                CapturePanel(".portrait.png");
                portrait=true;
            } else if (!(i%(cinematic?90:20))) Render();
            if (mission->readyTick && !s.objectives.items.empty() && !mission->inactive &&
                !mission->locked && !mission->movie.Active() && s.sim.mTick>=40) break;
        }
        std::printf("Campaign input tick %d loaded %d active %d locked %d movie %d paused %d stopped %d dialog %d\n",
                    s.sim.mTick,int(!mission->loading),int(!mission->inactive),int(mission->locked),
                    int(mission->movie.Active()),int(controls.paused),int(s.sim.mStopped),int(mission->dialog.IsOpen()));
        commander=mission->Commander();
        Require(commander && mission->readyTick && !mission->loading && !s.objectives.items.empty() &&
                !mission->inactive && !mission->locked && !s.sim.mStopped && mission->transmissions,"Mission became interactive");
        Require(panels.objectives && !mission->movie.Active() && portrait,"Mission HUD");
        Require(briefing==(mission->movieFrames>0),"Campaign movie capture");
        stockskirmish::Script(s.sim.mLua,"assert(UIGetTransitionToGame())");
        auto focus=v.controller.Focus();
        std::printf("Campaign camera %.1f %.1f distance %.1f movie frames %u\n",
                    focus.x,focus.z,v.controller.Distance(),mission->movieFrames);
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
        for (int i=0;i<100 && commander->mQueue->First();++i) Update(.1);
        auto pos=commander->mPosition;
        auto distance=std::hypot(pos.x-origin.x,pos.z-origin.z);
        auto remaining=std::hypot(pos.x-goal.x,pos.z-goal.z);
        std::printf("Campaign move %.2f remaining %.2f tick %d\n",distance,remaining,s.sim.mTick);
        Require(distance>6 && remaining<2,"Mission commander movement");
        CapturePanel(".moved.png");
        if (checkCampaignFiles) return;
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
    LPARAM ControlPoint(const char* name) {
        auto* e=panels.Find(name);
        if (!e) throw std::runtime_error(std::string("Unknown panel button ")+name);
        int x=(e->rect.x0+e->rect.x1)/2,y=(e->rect.y0+e->rect.y1)/2;
        if (panels.files.panel.Visible() && e->name=="lb_manager") {
            auto* list=panels.files.panel.Rows();
            Require(list && list->font && list->Count(),"File list row");
            x=e->rect.x0+6;
            y=e->rect.y0+(list->font->height+list->Leading())/2;
            Require(list->Row(float(y))==0,"First save position");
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
    void PanelClick(const char* name,bool right=false,unsigned mods=0) {
        auto pos=ControlPoint(name);
        host.Post(WM_MOUSEMOVE,mods,pos);
        host.Post(right?WM_RBUTTONDOWN:WM_LBUTTONDOWN,mods|(right?MK_RBUTTON:MK_LBUTTON),pos);
        host.Post(right?WM_RBUTTONUP:WM_LBUTTONUP,mods,pos);
        host.Post(WM_CAPTURECHANGED);
        controls.Poll();
    }
    void CapturePanel(const char* suffix) {
        auto path=output?std::string(output)+suffix:std::string{};
        Render(true,output?path.c_str():nullptr);
    }
    void CheckPauseOptions(bool accept,bool verifySliders=false) {
        Require(exercise && !IsWindowVisible(host.window) && !controls.paused &&
                !s.sim.mStopped && !panels.Modal(),"Pause options preconditions");
        auto& profile=s.profile.data;
        std::string prefix="profile.profiles."+std::to_string(profile.ReadInt("profile.current",-1))+".options.";
        int before=profile.ReadInt(prefix+"wheel_sensitivity",40);
        const auto tick=s.sim.mTick;
        PanelClick("menu");
        PanelClick("b_options");
        auto& view=panels.options;
        Require(view.Visible() && controls.paused && !panels.hud.MenuVisible() && InputLocked(),
                "Open PC options from pause");
        Update(.2);
        Require(tick==s.sim.mTick,"Options pause time");
        PanelClick("btn_controls");
        PanelClick("controls_1_rightarr");
        PanelClick("controls_2_btn");
        Require(view.Find("dropdown_listbox") && view.Find("dropdown_listbox")->visible,"Pause dropdown");
        Key(VK_ESCAPE);
        Require(view.Visible() && !view.Find("dropdown_listbox")->visible,"Pause dropdown close");
        PanelClick("controls_4_btn");
        Require(view.Find("scrollbar_down"),"Pause bindings page");
        PanelClick("scrollbar_down");
        if (accept || mission) CapturePanel(".pause_bindings.png");
        Key(VK_ESCAPE);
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
        if (accept || mission) CapturePanel(".pause_advanced.png");
        Key(VK_ESCAPE);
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
                s.sim.mTick==tick && after==before+(accept?5:0) && !lua_gettop(s.L),"Exit PC options");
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
        graph.reset();
        host.Post(WM_KEYUP,VK_SHIFT);
        controls.Poll();
        Render();
        Require(!s.input.ActiveGraph() && !orders.ModelDraws(),"Queued models released");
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
        CapturePanel(".commander.png");
        construction.Tabs();
        PanelClick("menu");
        Update(.25);
        Require(ui.MenuVisible() && controls.paused && s.sim.mTick==tick,"Menu pause");
        CapturePanel(".menu.png");
        PanelClick("b_save");
        Require(panels.files.panel.Visible() && controls.paused,"Save panel");
        Key(VK_ESCAPE);
        Require(!panels.files.panel.Visible() && ui.MenuVisible(),"Cancel save");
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
        Key(VK_ESCAPE);
        Require(ui.MenuVisible() && controls.paused,"Escape menu");
        Key(VK_ESCAPE);
        Require(!ui.MenuVisible() && controls.paused,"Preserve existing pause");
        Key(VK_PAUSE);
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
        Key(VK_HOME);
        auto button=ControlPoint("menu");
        auto middle=MAKELPARAM(int(width)/2,int(height)/2);
        host.Post(WM_LBUTTONDOWN,MK_LBUTTON,button);
        host.Post(WM_MOUSEMOVE,MK_LBUTTON,middle);
        host.Post(WM_LBUTTONUP,0,middle);
        host.Post(WM_CAPTURECHANGED);
        controls.Poll();
        Require(!ui.MenuVisible() && s.driver.mSelection.Contains(0),"Cancelled panel press");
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
        Key(VK_ESCAPE);
        Require(!ui.ShowingFireOptions() && !ui.MenuVisible(),"Close fire options");
        PanelClick("btn_eng");
        Require(!s.driver.mSelection.Contains(0) && s.view.selected.size()==1,"Idle engineer button");
        auto* engineer=ui.Find("btn_eng");
        Require(engineer && ui.BuildersFor(*engineer).size()==2,"Two idle engineers");
        auto ids=ui.BuildersFor(*engineer);
        Require(s.driver.mSelection.Contains(ids[0]),"First idle engineer");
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
        Key(VK_HOME);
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
        auto start=v.controller.TargetDistance();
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
        Key(VK_HOME);
        Require(!lua_gettop(s.L) && !panels.hud.MenuVisible(),"Console command stack balance");
        std::printf("Stock hotkeys for attack, patrol, repair, capture, reclaim, move and zoom passed\n");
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
        CapturePanel(".selection.png");
        PanelClick(group.c_str());
        Require(s.view.selected.size()==2 && s.driver.mSelection.Contains(1) &&
                s.driver.mSelection.Contains(2),"Select both engineers");
        ModifiedKey(VK_CONTROL,'1');
        for (unsigned id:{1u,2u})
            Require(s.receiver.FindUnit({id})->HasSelectionSet("1"),"Create engineer control group");
        Render(true);
        group=mixed();
        PanelClick(group.c_str(),true);
        Render(true);
        Require(s.view.selected.size()==1 && s.driver.mSelection.Contains(0) &&
                !ui.SelectionVisible() && ui.ProductionVisible(),"Exclude engineers");
        std::printf("Box selection 3 units 2 groups, selected 2 engineers then excluded them\n");
        ModifiedKey(VK_SHIFT,'1');
        Require(s.view.selected.size()==3 && s.driver.mSelection.Contains(0),"Append control group");
        Key('1');
        Require(s.view.selected.size()==2 && s.driver.mSelection.Contains(1) &&
                s.driver.mSelection.Contains(2),"Recall engineer control group");
        Key(VK_OEM_COMMA);
        Require(s.view.selected.size()==1 && s.driver.mSelection.Contains(0),"Select commander by category");
        Require(!lua_gettop(s.L),"Control group stack balance");
        std::puts("Stock Ctrl-1, Shift-1, 1 and Comma passed");
        Render(true);
    }
    void CheckResearch() {
        auto& tree=*panels.research;
        int tick=s.sim.mTick;
        PanelClick("b_research");
        auto points=tree.Available();
        Require(tree.Open() && tree.Group()=="LAND" && points>=5,"Research HUD open");
        std::printf("Research tree %u land nodes %u links %d points\n",
                    tree.Nodes(),tree.Links(),tree.Available());
        Require(tree.Nodes()>0 && tree.Links()>0,"Research node links");
        CapturePanel(".research.png");
        for (auto* tab:{"rb_air","rb_naval","rb_structures","rb_commander","rb_land"}) {
            PanelClick(tab);
            Require(tree.Open() && tree.Nodes()>0,"Research tab");
            std::printf("Tab %s %u nodes\n",tree.Group().c_str(),tree.Nodes());
            Render(true);
        }
        PanelClick("button_close");
        Require(!tree.Open(),"Close research by button");
        Key(VK_TAB);
        Require(tree.Open() && tree.Group()=="LAND","Tab research shortcut");
        PanelClick("ULB_RADAR");
        Require(!tree.LastPurchase() && tree.Available()==points,"Locked item");
        host.Post(WM_MOUSEMOVE,0,ControlPoint("ULB_REGENERATION"));
        controls.Poll();
        CapturePanel(".research-tip.png");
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
        Key(VK_ESCAPE);
        Require(!tree.Open() && !panels.hud.MenuVisible() && !host.quit && s.sim.mTick==tick+24,
                "Leave research safely");
        stockskirmish::Script(s.L,
            "assert(IsCompletedResearch(GetResearchId('ULB_REGENERATION')) and "
            "IsCompletedResearch(GetResearchId('ULB_RADAR')) and GetResearchCosts()==0)");
        std::printf("HUD research confirmed regeneration and radar at tick %d\n",s.sim.mTick);
    }
    void CheckHunker() {
        PanelClick("btn_acu");
        Key(VK_HOME);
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
        Require(!ability().mEnabled && !button->visible && !clock->visible,"Hunker research lock");
        auto& tree=*panels.research;
        PanelClick("b_research");
        PanelClick("rb_commander");
        for (auto name:{"UCB_HEALTH","UCB_REGENERATION","UCA_HUNKER"}) {
            for (int n=0;n<70 && tree.Available()<2;++n) advance(50);
            std::printf("Commander research %s available %d at tick %d\n",name,tree.Available(),s.sim.mTick);
            Require(tree.Available()>=2,"Commander research income");
            PanelClick(name);
            Require(tree.LastPurchase(),"Commander research path");
            advance(20);
        }
        Key(VK_ESCAPE);
        Render(true);
        Require(!tree.Open() && ability().mEnabled && button->visible && button->enabled &&
                button->style.textures[0]=="/textures/ui/common/icons/orders/pc_hunker_u.dds",
                "Hunker button after research");
        PanelClick("orders_abil_08",true);
        advance(4);
        Require(!ability().mActivated,"Right click started Hunker");
        auto pos=ControlPoint("orders_abil_08");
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
        advance(24);
        Require(ability().mActivated && button->enabled && !move->enabled,"Hunker toggle delay");
        CapturePanel(".hunkered.png");
        PanelClick("orders_abil_08");
        advance(8);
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
        PanelClick("orders_abil_08");
        advance(48);
        Require(ability().mState==EAST_Ready && !ability().mActivated && !clock->visible &&
                button->enabled && move->enabled,"Hunker ready again");
        std::printf("HUD Hunker slot 8 active %d cooldown %d ready %d\n",active,cooldown,s.receiver.tick);
    }
    void CheckOutcome(bool won) {
        Require(exercise && !IsWindowVisible(host.window) && results && s.sim.mTick==10,
                "Hidden skirmish outcome setup");
        // The test-only commander death is not a recorded player command.
        // Victory rules, focus changes, notices and the end delay are live.
        stockskirmish::Script(s.sim.mLua,won?
            "ArmyBrains[2]:GetListOfUnits(categories.COMMAND,false)[1]:Kill()":
            "ArmyBrains[1]:GetListOfUnits(categories.COMMAND,false)[1]:Kill()");
        while (s.sim.mTick<200 && !s.sim.mStopped && results->notices.lastMusic.empty()) Beat();
        int first=s.sim.mTick;
        auto cue=std::string("SC2/MUSIC/MP/")+(won?"Win":"Lose");
        Require(!s.sim.mStopped && !ShowingResults() && results->notices.lastMusic==cue,
                "Skirmish notice precedes summary");
        auto& layers=panels.production.layers;
        unsigned labels=0;
        for (auto* child:layers.frame->mChildren)
            if (auto* text=dynamic_cast<CMauiText*>(child);text && !text->mHidden) {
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
        Require(s.sim.mStopped && s.receiver.stopped && s.sim.mTick-first>=150 &&
                ShowingResults() && results->view.Summary().localWon==won,"Final skirmish beat");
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
        Update(.2);
        Require(s.sim.mTick==tick && view.Summary().populated && view.Summary().players.size()==2 &&
                view.Summary().scores.size()==2 && view.Find("btn_quit"),"Summary scores and stopped game");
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
            Require(view.LastSaved()==name+".SC2Replay" && view.Find("btn_quit"),"Save replay from results");
            LocalReplay replayCopy;
            Require(replayCopy.Open(view.LastSaved()) && replayCopy.beats==unsigned(tick),
                    "Manual replay stream");
            std::printf("Menu results players %zu saved %s beats %u\n",view.Summary().players.size(),
                        view.LastSaved().c_str(),replayCopy.beats);
        } else {
            auto* save=view.Find("btn_savereplay");
            Require(save && !save->enabled,"Save Replay requires a recording");
        }
        click("btn_quit");
        Require(!view.Visible() && s.sim.mTick==tick && view.Change(panels.files.change),
                "Close summary without advancing world");
    }

    void CheckReplay() {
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
        Update(0);
        Require(s.sim.mTick==10 && bar.Find("label_clock")->style.text=="00:00:01" &&
                !watch.Paused() && !watch.Finished(),"Initial replay clock");
        CapturePanel(".observer.png");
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
        Key(VK_PAUSE);
        Key(VK_ADD);
        Require(watch.Paused() && watch.Speed()==1 && !controls.paused,"Replay keyboard hold");
        Key(VK_MULTIPLY);
        Key(VK_PAUSE);
        Require(watch.Speed()==0 && !watch.Paused(),"Replay keyboard resume");
        for (int i=0;i<10;++i) click("b_speed_plus");
        Require(watch.Speed()==10 && bar.DisplayedSpeed()==10,"Replay speed limit");
        Update(.25);
        Require(s.sim.mTick==36,"Replay tenfold time");
        CapturePanel(".fast.png");
        for (int i=0;i<40 && !watch.Finished();++i) Update(.25);
        Update(.25);
        Require(watch.Finished() && !watch.ReturnToTitle() && s.sim.mTick==485 &&
                bar.Find("b_end_lit")->visible && bar.Find("label_clock")->style.text=="00:00:48" &&
                !bar.Find("b_speed_plus")->enabled,"Replay last frame held");
        CapturePanel(".finished.png");
        click("b_end_lit");
        Require(watch.ReturnToTitle() && panels.files.change.kind==SessionChange::Kind::Lobby &&
                !host.quit && !lua_gettop(s.L) && !lua_gettop(s.sim.mLua),"Replay exit to title");
        std::printf("Replay player tick %d speed %d focus %u observer %u\n",s.sim.mTick,watch.Speed(),
                    s.receiver.FocusArmy(),s.db.mSource);
        v.library.Verify();
    }

    void CheckCampaignFiles(stocksave::Session& slot) {
        Require(mission && mission->test && !IsWindowVisible(host.window) && slot.Campaign() &&
                mission->menu.campaign=="SC2_CA_U01","Hidden Prime Target file test");
        const auto& game=slot.Manager().mGame;
        Require(game.mUnknown158==2 && game.mUnknown15C,"Saved mission settings");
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
            Require(files.lastSaved==file && !files.change && controls.paused &&
                    LocalSaveSlots::Inspect(file)==LocalSaveSlots::Kind::Campaign,"Campaign file published");
            PanelClick("b_resume");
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
            auto* commander=mission->Commander();
            Require(commander->mSelectionSets.count("checkpoint"),"Restored mission group");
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

    void CheckFiles(stocksave::Session& slot) {
        auto* commander=s.receiver.FindUnit({0});
        Require(commander && commander->mBlueprint->mBlueprintId=="ucl0001","Open Palms Cybran commander");
        auto& files=panels.files;
        const auto stem="Resume_"+std::to_string(GetCurrentProcessId());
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
            while (s.sim.mTick<45) Beat();
            Update(0);
            PanelClick("menu");
            show("b_load");
            Key(VK_ESCAPE);
            Require(!dialog.Visible() && panels.hud.MenuVisible(),"Escape to pause menu");
            show("b_save");
            type(stem);
            CapturePanel(".save.png");
            PanelClick("b_01");
            if (dialog.Visible()) throw std::runtime_error("Save failed "+dialog.LastError());
            Require(files.lastSaved==stem+".sav" && !files.change && controls.paused &&
                    s.sim.mTick==45,"Saved while paused");
            show("b_save");
            type(stem);
            Key(VK_RETURN);
            Require(dialog.Visible() && dialog.DialogOpen() &&
                    dialog.LastError()=="Choose a new name.","Duplicate save blocked");
            CapturePanel(".duplicate.png");
            PanelClick("b_1_1");
            Require(dialog.Visible() && !dialog.DialogOpen(),"Dismiss duplicate warning");
            PanelClick("b_03");
            PanelClick("b_resume");
            for (int i=0;i<20;++i) Beat();
            Update(0);
            PanelClick("menu");
            show("b_load");
            PanelClick("lb_manager");
            CapturePanel(".load.png");
            PanelClick("b_01");
            Require(files.change.kind==SessionChange::Kind::Load && files.change.file==stem+".sav" &&
                    s.sim.mTick==65 && !host.quit,"Load chosen from a later tick");
            std::printf("Load requested tick %d\n",s.sim.mTick);
        } else if (checkPhase==1) {
            Require(slot.Loaded() && s.sim.mTick==45 && commander->mSelectionSets.count("primary") &&
                    launch.map.id=="sc2_mp_002" && launch.start==3 && launch.enemyStart==6 &&
                    launch.match.sides.size()==2 && ai,"Reload map, army and named selection");
            CapturePanel(".loaded.png");
            PanelClick("btn_acu");
            Require(s.driver.mSelection.Contains(0),"Loaded selection");
            auto goal=commander->mPosition;
            goal.x+=8;
            Click(goal,true);
            for (int i=0;i<90;++i) Beat();
            Update(0);
            auto at=commander->mPosition;
            std::printf("Resumed tick %d move %.2f %.2f expected %.2f %.2f\n",
                        s.sim.mTick,at.x,at.z,goal.x,goal.z);
            Require(s.sim.mTick==135 && std::hypot(at.x-goal.x,at.z-goal.z)<1.f,"Move after load");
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
        Key(VK_HOME);
        auto from=v.controller.Focus();
        host.Post(WM_KEYDOWN,VK_RIGHT);
        controls.Poll();
        Update(.05);
        host.Post(WM_KEYUP,VK_RIGHT);
        controls.Poll();
        Require(v.controller.Focus().x>from.x,"Camera pan");
        Key(VK_HOME);
        std::printf("Window hidden, selection, pause, wheel, pan and home passed\n");

        v.Focus(commander.mPosition.x,commander.mPosition.z,330);
        Render(true);
        std::printf("Strategic icons %u resources %u at distance %.0f\n",
                    worldIcons,worldResources,v.controller.Distance());
        Require(worldIcons>=3 && worldResources>0,"Strategic zoom");
        Key(VK_HOME);
        Render();
        CheckRoute(commander);
        construction.Select("uub0702");
        Require(GetUserCommandMode(s.L).name=="build","Generator placement mode");
        auto site=gpg::Vector3{662,s.sim.mMap->TerrainSample(662,351),351};
        Hover(site,draw::PlacementState::Valid);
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

    void Run(Player& player,stocksave::Session& slot) {
        auto& session=player.s;
        auto& data=slot.Original();
        auto* commander=session.receiver.FindUnit({0});
        Require(!IsWindowVisible(player.host.window),"Menu test became visible");
        Require(commander && commander->mBlueprint->mBlueprintId=="uul0001" && ai &&
                launch.map.id=="sc2_mp_105" && launch.match.sides.size()==2 &&
                launch.match.sides[0].personality.empty() && launch.match.sides[1].personality=="Normal",
                "Menu seats after session transition");
        auto& change=player.panels.files.change;
        if (phase==0) {
            Require(!slot.Loaded() && data.mRandomSeed==1234,"Fresh menu seed");
            teams=data.mTeamInfo;
            scenario=data.mScenarioInfo;
            CheckMap(player,launch,output);
            commander->AddSelectionSet("menu");
            saved="Menu_"+std::to_string(GetCurrentProcessId())+".sav";
            if (!slot.Save(saved.c_str(),session)) throw std::runtime_error("Menu save "+slot.LastError());
            std::printf("Menu saved %s tick %d\n",saved.c_str(),session.sim.mTick);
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
                for (int i=0;i<10;++i) player.Beat();
                player.Update(0);
                std::printf("Menu restarted tick %d\n",session.sim.mTick);
                player.CheckPauseOptions(true,true);
                player.PanelClick("menu");
                player.PanelClick("b_quit");
                Require(player.panels.hud.ConfirmingExit(),"Menu end confirmation");
                player.PanelClick("b_1_2");
                player.CheckResults();
                Require(change.kind==SessionChange::Kind::Lobby && !player.host.quit,"Return to title");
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
                player.CheckPauseOptions(false);
                std::printf("Menu resumed tick 30 to %d move %.2f %.2f\n",session.sim.mTick,position.x,position.z);
                player.PanelClick("menu");
                player.PanelClick("b_quit");
                Require(player.panels.hud.ConfirmingExit(),"Loaded menu end confirmation");
                player.PanelClick("b_1_2");
                player.CheckResults(false,true);
                Require(change.kind==SessionChange::Kind::Lobby && !player.host.quit && session.sim.mTick==120,
                        "Loaded summary exit");
                std::printf("Loaded results players 2 tick %d replay disabled\n",session.sim.mTick);
                player.host.quit=true;
            }
        }
        ++phase;
    }
} menuCheck;

void ObserveReplay(Sim& sim,freshproduction::LocalClient& client,stockreplay::Playback& playback,
                   std::unique_ptr<MatchLoading>& loading) {
    Require(bool(loading),"Replay launch requires a title selection");
    SetLoadingTransition(sim.mLua,loading->screen.Transition());
    launch.Recover(playback.Match());
    launch.menuSpeed=false;
    VisionDB vision(float(sim.mMap->Width()),float(sim.mMap->Height()));
    stockworld::Session s(sim,client);
    s.receiver.vision=&vision;
    loading->Update();
    Player p(*window,s,nullptr,nullptr,&playback);
    loading->Finish();
    loading.reset();
    if (!window->quit) {
        if (exercise) p.CheckReplay();
        else p.Play();
    }
    nextSession=std::move(p.panels.files.change);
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
            const auto& game=slot.Manager().mGame;
            campaign->campaign=game.mUnknown48;
            launch.match.id=campaign->campaign;
            launch.menuSpeed=false;
            ai=true;
            std::printf("Campaign restore %s tick %d difficulty %d skip %d\n",campaign->campaign.c_str(),
                        sim.mTick,int(game.mUnknown158),int(game.mUnknown15C));
        } else launch.Recover(stockreplay::detail::Describe(slot.Original(),ai));
    }
    VisionDB vision(float(sim.mMap->Width()),float(sim.mMap->Height()));
    stockworld::Session s(sim,client,retained?&retained->context.prefs:nullptr);
    if (!recording.Attach(s)) std::printf("Replay unavailable %s\n",recording.LastError().c_str());
    s.receiver.vision=&vision;
    if (loading) loading->Update();
    std::unique_ptr<CampaignPlayer> mission;
    if (campaign) mission=std::make_unique<CampaignPlayer>(s,*services,loading,slot.Loaded());
    Player p(*window,s,&slot,mission.get(),nullptr,retained,&recording);
    if (loading && (!mission || slot.Loaded())) {
        if (mission) mission->readyTick=sim.mTick;
        loading->Finish();
        if (loading->test) stockskirmish::Script(sim.mLua,"assert(UIGetTransitionToGame())");
        loading.reset();
    }
    if (window->quit) return;
    if (checkCampaignFiles) p.CheckCampaignFiles(slot);
    else if (mission && exercise) p.CheckCampaign();
    else if (mission) p.Play();
    else if (checkOutcome) p.CheckOutcome(checkOutcome>0);
    else if (menuCheck.enabled) {
        Require(recording.Recording()!=slot.Loaded(),"Menu recording ownership");
        stockskirmish::Script(s.L,slot.Loaded()?"assert(not SessionIsBeingRecorded())":
                                                   "assert(SessionIsBeingRecorded())");
        menuCheck.Run(p,slot);
    }
    else if (checkController) CheckController(p);
    else if (checkTeam) team.Verify(p);
    else if (checkFiles) p.CheckFiles(slot);
    else if (launch.inspect) CheckMap(p,launch,output);
    else if (exercise) p.Exercise();
    else p.Play();
    nextSession=std::move(p.panels.files.change);
    // A restore has no pending lobby launch. Rebuild the operation from its
    // own manager so Restart cannot pick up the last game played at the title.
    if (slot.Loaded() && campaign && nextSession.kind==SessionChange::Kind::Restart) {
        const auto& game=slot.Manager().mGame;
        nextSession={SessionChange::Kind::Campaign,game.mUnknown48,int(game.mUnknown158),bool(game.mUnknown15C)};
    }
    if (checkTeam && team.index<team.times.size())
        nextSession={SessionChange::Kind::Load,team.File(team.index)};
    client.onFrame={};
}
} // namespace stockplay

int main(int argc,char** argv) {
    using namespace stockplay;
    if (argc<4) return 2;
    std::string mode=argv[3];
    checkController=mode=="--test-controller";
    checkOutcome=mode=="--test-skirmish-victory"?1:mode=="--test-skirmish-defeat"?-1:0;
    const bool fixed=checkController || mode=="--exercise" || mode=="--exercise-ai";
    const bool testLobby=mode=="--test-lobby" || mode=="--test-team" || mode=="--test-solo";
    menuCheck.enabled=mode=="--test-frontend-files";
    const int testFaction=mode=="--test-frontend-cybran"?2:mode=="--test-frontend-illuminate"?3:1;
    escapeMovie=mode=="--test-campaign-escape";
    checkWave=mode=="--test-campaign-wave";
    checkCombat=mode=="--test-campaign-combat" || checkWave;
    checkCampaignFiles=mode=="--test-campaign-files";
    if (checkCampaignFiles) {
        auto id=std::to_string(GetCurrentProcessId())+".sav";
        campaignFiles={"First_"+id,"Later_"+id};
    }
    const int campaignMode=mode=="--test-campaign" || checkCampaignFiles || checkCombat?1:mode=="--test-campaign-intro" || escapeMovie?2:0;
    const bool testReplay=mode=="--test-replay-menu";
    const bool testFrontend=testReplay || campaignMode || checkOutcome || menuCheck.enabled ||
                            mode=="--test-frontend" || testFaction!=1;
    const bool frontend=testFrontend || mode=="--frontend";
    const bool setup=testLobby || mode=="--lobby";
    checkFiles=mode=="--check-load";
    checkTeam=mode=="--check-team-load";
    exercise=fixed || testFrontend || testLobby || checkFiles || checkTeam;
    ai=checkTeam || mode=="--ai" || mode=="--exercise-ai";
    try {
        Window::ReadSize(argc,argv);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Invalid display request %s\n",e.what());
        return 2;
    }
    if ((exercise && argc>5) || ((mode=="--lobby" || mode=="--frontend") && argc!=4)) return 2;
    if (argc==5 && exercise) output=argv[4];
    std::setvbuf(stdout,nullptr,_IONBF,0);
    // The system clock starts with the application, before loading, movies
    // or a camera's first switch back from simulation time.
    (void)Moho::GameTimer();
    try {
        if (!fixed && !setup && !frontend && !checkFiles && !checkTeam) launch.Read(argc,argv,ai,output);
        exercise=exercise || launch.inspect;
        Window host(!exercise);
        window=&host;
        PlayerAudio audio(argv[1],exercise);
        std::unique_ptr<CUserPrefs> profile;
        std::unique_ptr<MenuLaunchState> menu;
        std::string loadFile;
        std::unique_ptr<LocalReplay> replay;
        host.returnToMenu=frontend;
        auto showMenu=[&]() {
            menu.reset();
            host.events.clear();
            if (!profile) profile=std::make_unique<CUserPrefs>();
            menu=std::make_unique<MenuLaunchState>(argv[1],argv[2],*profile);
            {
                FrontendWindow screens(host,*menu,output);
                int operation=(testReplay || campaignMode) && nextSession.kind==SessionChange::Kind::Lobby?-1:campaignMode;
                if (nextSession.kind==SessionChange::Kind::Campaign) {
                    screens.ContinueCampaign(launch,ai,nextSession.file,nextSession.difficulty,nextSession.skipNIS,
                                              testFrontend);
                } else if (checkCampaignFiles && nextSession.kind==SessionChange::Kind::Lobby) {
                    Require(checkPhase==2 || checkPhase==3,"Return to campaign files");
                    if (!screens.Run(launch,ai,true,campaignFiles[checkPhase-2],1,int(checkPhase))) return false;
                } else if (!screens.Run(launch,ai,testFrontend,menuCheck.saved,testFaction,operation,testReplay)) return false;
                loadFile=std::move(screens.load.file);
                replay=std::move(screens.load.replay);
            }
            return true;
        };
        if (frontend && !showMenu()) return testFrontend?1:0;
        if (campaignMode) Require(menu && menu->campaign=="SC2_CA_U01" && menu->pending,
                                  "Initial campaign operation");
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
            int rc=team.Create(argv[1]);
            if (rc) return rc;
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
                }
                menu->Remount(argv[1],argv[2]);
                loading=std::make_unique<MatchLoading>(host,menu->dialog,menu->textures);
                loading->Open(testFrontend,capture.empty()?nullptr:capture.c_str());
            }
            bool mission=menu && (loadFile.empty()?!menu->campaign.empty():
                                   LocalSaveSlots::Inspect(loadFile)==LocalSaveSlots::Kind::Campaign);
            std::unique_ptr<CampaignServices> services;
            auto* pending=menu && !replay && loadFile.empty()?menu->pending.get():nullptr;
            if (checkOutcome && pending) pending->mFlag24=false;
            const bool record=MatchRecording::Eligible(pending);
            MatchRecording recording(pending);
            auto play=[&](Sim& sim,freshproduction::LocalClient& client,stocksave::Session& slot) {
                Observe(sim,client,slot,loading,services.get(),recording,menu.get());
            };
            stockskirmish::Loading progress;
            if (loading) progress.wait=[&](unsigned ms) { if (loading) loading->Wait(ms); };
            if (mission) {
                services=std::make_unique<CampaignServices>(*menu,testFrontend);
                progress.groups=&menu->dialog.groups;
                progress.mountMission=[&] {
                    for (auto* name:{"projectiles.scd","effects.scd"}) {
                        auto path=std::string(argv[1])+"/"+name;
                        DISK_GetFileSystem()->AddSearchPath(path.c_str(),"/",false);
                    }
                    menu->Movies(argv[1]);
                };
            }
            int rc;
            if (replay) {
                auto watch=[&](Sim& sim,freshproduction::LocalClient& client,stockreplay::Playback& stream) {
                    ObserveReplay(sim,client,stream,loading);
                };
                rc=stockreplay::Run(*replay,watch,argv[1],argv[2],device,progress);
                replay.reset();
            } else {
                rc=stocksave::Run(ai,play,argv[1],argv[2],device,
                                  loadFile.empty()?nullptr:loadFile.c_str(),choice,{},
                                  menu?menu->pending.get():nullptr,progress);
            }
            services.reset();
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
                        Require(saved.Open(name) && saved.beats==recording.Beats() &&
                                saved.header.mName==pending->mName && saved.header.mInfo &&
                                saved.header.mInfo->mTeamInfo.size()==2 &&
                                saved.header.mInfo->mRandomSeed==pending->mInfo->AsNew()->mRandomSeed,
                                "Recorded menu replay header and stream");
                    }
                }
            }
            if (menu && menu->pending) {
                menu->pending.reset();
                if (nextSession.kind==SessionChange::Kind::Restart && !host.quit) {
                    Require(menu->restart.Begin(menu->context.launches),"Restart menu session");
                    menu->Prepare(launch,ai);
                }
            }
            loadFile=nextSession.kind==SessionChange::Kind::Load?nextSession.file:std::string{};
            if (nextSession.kind==SessionChange::Kind::Campaign && !host.quit) {
                if (!showMenu()) return testFrontend?1:0;
            } else if (nextSession.kind==SessionChange::Kind::Lobby && !host.quit) {
                if (!showMenu()) return testFrontend?1:0;
                if (testReplay || (campaignMode && !checkCampaignFiles)) return 0;
            }
        } while (nextSession && !host.quit);
        if (checkTeam) Require(team.index==team.times.size(),"Incomplete team save checks");
        if (checkFiles) Require(checkPhase==3,"Missing save transitions");
        if (checkCampaignFiles) Require(checkPhase==5,"Missing campaign transitions");
        if (menuCheck.enabled) Require(menuCheck.phase==3,"Missing menu game transitions");
        return 0;
    } catch (const MatchLoading::Closed&) {
        return testFrontend?1:0;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Skirmish window failed at %s\n",e.what());
        return 1;
    }
}
