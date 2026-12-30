#pragma once
#include "stock_frontend_native.h"
#include "stock_play_loading.h"
#include "stock_play_profile.h"
#include "stock_option_scripts.h"
#include "../src/moho/CameraList.h"
#include "../src/moho/SteamMapPacks.h"
#include "stock_play_startup.h"
#include "stock_play_skirmish_results.h"
#include <filesystem>
#include "stock_play_lobby.h"
#include "stock_replay_session.h"
#include "../src/moho/UIDialog.h"
#include "../src/moho/FrontendOptions.h"
#include "../src/moho/CampaignMenu.h"
#include "../src/moho/CampaignSummary.h"
#include "../src/moho/UISceneScrollBar.h"
#include <chrono>

namespace stockplay {
struct PackCheck {
    const char* map=nullptr;
    bool present=false,enabled=false;
};

// Keep the profile and the session's user Lua state alive until its client
// manager has been released, even after removing the menu scenes.
struct MenuLaunchState {
    MenuFiles files;
    MenuImages textures;
    // The title VM holds closures pointing at this menu until it closes.
    FrontendOptions options{Console::Get()};
    stockfrontend::Context context;
    PCStartup startup{context};
    LoadingDialog dialog{context};
    OptionScripts settings{context.ui};
    SkirmishResultsLaunch results;
    SteamMapPacks packs;
    bool entered=false;
    std::string campaign;
    std::unique_ptr<SessionLaunch> pending;
    SessionRestartData restart;

    MenuLaunchState(const char* data,const char* effects,MenuPreferences& profile,SteamMapPacks available={})
        :files(data,effects),context(&profile.Open()),packs(available) {
        Movies(data);
        settings.Bind(context.L,dialog.playback);
        // This local launcher has no account change to apply. The display
        // already reads the selected player's settings before the title.
        const int current=context.prefs.ReadInt("profile.current",0);
        if (context.prefs.HasFile() && current>0 &&
            !context.prefs.ReadString("profile.profiles."+std::to_string(current)+".Name","").empty())
            options.host.profileName.clear();
        // The PC profile creator supplies a fullscreen default. Start new
        // preview profiles in a window, without replacing a saved selection.
        if (LuaIsNil(context.prefs.Option("primary_adapter"))) {
            EnsureUserProfile(context.L,"Default");
            context.Script(R"lua(
local prefs = import('/lua/user/prefs.lua')
local video = prefs.GetFromCurrentProfile('options') or {}
video.primary_adapter = 'windowed'
prefs.SetToCurrentProfile('options', video)
)lua");
        }
    }
    void Remount(const char* data,const char* effects) {
        if (entered) {
            files.Mount(data,effects);
            Movies(data);
        }
        entered=true;
    }
    void Movies(const char* data) {
        auto movies=std::filesystem::path(data).parent_path()/"movies";
        DISK_GetFileSystem()->AddSearchPath(movies.string().c_str(),"/movies",true);
    }
    bool SkirmishDLC() const {
        if (!packs.Available()) return false;
        auto enabled=context.prefs.Option("DLCEnabled");
        if (LuaIsNil(enabled) || !enabled.Push()) return false;
        bool result=lua_toboolean(enabled.State(),-1)!=0;
        lua_pop(enabled.State(),1);
        return result;
    }
    void Recover(Launch& launch,stockskirmish::Match seats) {
        // A direct launch, saved game or replay may arrive without a trip
        // through Create Game. Respect the profile choice on these paths.
        if (!context.maps.FindMap(seats.id)) {
            if (SkirmishDLC())
                context.maps.LoadWithPacks(context.L,[this](int pack) { return packs.Contains(pack); });
            else context.maps.Load();
        }
        launch.Recover(std::move(seats),context.maps);
    }
    void Prepare(Launch& launch,bool& ai,bool test=false) {
        pending=context.launches.Take();
        Require(pending && pending->mInfo && pending->mInfo->AsNew() && pending->mClients &&
                pending->mLocalIndex==0,"Menu did not supply a local game");
        auto& info=*pending->mInfo->AsNew();
        campaign.clear();
        if (!pending->mManager) {
            // The PC Lua startup protocol queues a local launch directly.
            // Its scenario and team bytes are consumed unchanged by SimBoot.
            campaign=stocksave::detail::ScriptOperation(LuaDecode(info.mScenarioInfo,context.L));
            if (campaign.empty()) {
                auto seats=stockreplay::detail::Describe(info,ai);
                Recover(launch,std::move(seats));
            } else {
                launch.match.id=campaign;
                ai=true;
            }
            launch.menuSpeed=false;
            restart.Capture(*pending);
            std::printf("PC launch %s armies %zu seed %u record %d\n",
                        pending->mName.c_str(),info.mTeamInfo.size(),info.mRandomSeed,int(pending->mFlag24));
            return;
        }
        // A named campaign has no skirmish catalog entry or lobby seats.
        GSMGameData game;
        pending->mManager->ReadGame(game);
        if (game.mUnknownDD && game.mUnknown84=="Campaign") {
            campaign=game.mUnknown48;
            Require(!campaign.empty() && pending->mName=="/maps/"+campaign+"/"+campaign+".scmap",
                    "Campaign map name");
            // Campaign setup omits RandomSeed, so local launches normally
            // sample their own clock. Only hidden comparisons replay the
            // fixed clock supplied by the frontend test host.
            if (test) {
                Require(game.mUnknownBC==1234u,"Campaign test clock");
                info.mRandomSeed=game.mUnknownBC;
                std::printf("Campaign test seed %u\n",info.mRandomSeed);
            }
            launch.match.id=campaign;
            launch.menuSpeed=false;
            ai=true;
            restart.Capture(*pending);
            std::printf("Campaign launch %s armies %zu sources %zu teams %zu difficulty %d skip %d\n",
                        pending->mName.c_str(),info.mArmies.size(),info.mCommandSources.size(),
                        info.mTeamInfo.size(),int(game.mUnknown158),int(game.mUnknown15C));
            return;
        }
        // The simulation tears down its filesystem on exit. On restart the
        // frontend's catalog still owns the exact maps available at launch.
        launch.Recover(stockreplay::detail::Describe(info,ai),context.maps);
        launch.menuSpeed=true;
        launch.match.settings["GameSpeed"]=game.mUnknownDC?"adjustable":game.mUnknownD8>1?"fast":"normal";
        std::printf("Menu settings %s %s %s %s %s\n",launch.match.Option("GameSpeed").c_str(),
                    launch.match.Option("TeamSpawn").c_str(),launch.match.Option("Victory").c_str(),
                    launch.match.Option("NoRushOption").c_str(),launch.match.Option("FogOfWar").c_str());
        restart.Capture(*pending);
        std::printf("Menu launch %s armies %zu sources %zu teams %zu seed %u\n",
                    pending->mName.c_str(),info.mArmies.size(),info.mCommandSources.size(),
                    info.mTeamInfo.size(),info.mRandomSeed);
    }
};

struct FrontendWindow {
    Window& host;
    MenuLaunchState& session;
    stockfrontend::Context& ctx;
    Library library;
    D3DCommandScope graphics{library,session.textures.device};
    draw::UnitOverlay overlay{library};
    ViewResources viewResources{overlay,session.textures.device};
    ui::ScenePainter painter;
    DialogHost prompts;
    UIDialog dialog{prompts};
    CampaignHost campaignHost;
    CampaignMenu campaign{ctx.command,campaignHost};
    MenuLoad load{ctx.ui,ctx.L,ctx.launches,dialog,session.packs};
    FrontendOptions& options=session.options;
    FrontendSkirmish frontend;
    MenuBackground background;
    std::unique_ptr<ui::SceneMovie> preview;
    MainMenu& menu=frontend.main;
    SkirmishMenu& setup=frontend.setup;
    ui::Element* hover=nullptr;
    ui::Element* pressed=nullptr;
    int x=-1,y=-1,button=0;
    const char* path;

    FrontendWindow(Window& w,MenuLaunchState& f,const char* output)
        : host(w),session(f),ctx(f.context),painter(f.textures.device),
          frontend(ctx.ui,ctx.exit,ctx.prefs,ctx.L,ctx.maps,ctx.launches),path(output) {
        ctx.ui.host.width=width;
        ctx.ui.host.height=height;
        ctx.ui.host.device=&f.textures.device;
        if (!PlayerAudio::Enabled()) {
            frontend.host.reverb=[](const char*) {};
            frontend.host.play=[](const char*,SoundHandle&) {};
        }
        frontend.host.dlcAvailable=session.packs.Available();
        frontend.setupHost.hasMapPack=[this](int pack) { return session.packs.Contains(pack); };
        frontend.exclusionHost.load=[this](const char* alias,const char* file) {
            auto* scene=ctx.ui.stack.Load(alias,file);
            if (scene) PrepareLayers(*scene,painter,ctx.L);
            return scene;
        };
        viewResources.restoreScene=[this] {
            const bool resized=ctx.ui.host.width!=int(width) || ctx.ui.host.height!=int(height);
            // Popup placement uses the live viewport separately from the
            // scene layout. A resolution change can precede opening the lobby.
            frontend.setupHost.viewWidth=int(width);
            frontend.setupHost.viewHeight=int(height);
            options.host.viewWidth=int(width);
            options.host.viewHeight=int(height);
            ctx.ui.Resize(width,height);
            if (resized && setup.active) setup.Resize();
            // The PC creates each row at the group inset and only applies
            // its horizontal center flag during a later display layout.
            auto& editor=frontend.customAI;
            if (editor.open && editor.scene) editor.scene->Arrange(width,height);
        };
        frontend.customHost.labelWidth=[this](const char* font,const char* text) {
            return painter.Width(font,text);
        };
        frontend.prepareCustomAI=[this] {
            auto& editor=frontend.customAI;
            PrepareLayers(*editor.scene,painter,ctx.L);
            if (!painter.PrepareList(editor.list)) throw std::runtime_error(painter.Error());
        };
        frontend.releaseCustomAI=[this] {
            hover=pressed=nullptr;
            button=0;
        };
        session.results.Prepare(frontend);
        BindDialog();
        BindMenus();
        load.panel.Bind(frontend);
        load.panel.SetStatusFrame([this](bool) {
            if (path) {
                auto* scene=dialog.Current();
                auto* text=scene?scene->Find("t_dialog"):nullptr;
                Require(dialog.IsOpen() && text && text->visible &&
                        text->style.text==ctx.ui.scripts.Text("loading","save_load_menu"),
                        "Title file progress dialog");
            }
            Draw(load.panel.ReplaysVisible()?".opening_replay.png":".opening_title_save.png");
        });
        load.panel.BindReplays(frontend,[this](const LocalReplay& stream) {
            return load.CheckReplay(stream,load.panel.DLC());
        });
        options.display.context=[&w]() -> const GameDisplayHost::Context& {
            return w.RequestedDisplay();
        };
        // Use the same adapter classification as display setup when the PC
        // creates a profile. Existing options still come from the profile.
        options.setup.settings.adapterClass=[] { return CD3DDevice::Get().AdapterClass(0); };
        options.setup.settings.maxAnisotropy=[&w] { return w.MaxAnisotropy(); };
        options.setup.settings.modes=[&device=w.renderer](unsigned head,GameDisplaySettings::Modes& modes) {
            if (!head) device.GetDisplayModes(device.GetContext().adapter,modes);
        };
        options.setup.allowAdapterOptions=w.allowAdapterOptions;
        // An interactive primary view can apply the mode after dispatch.
        // A hidden capture must keep its private window dimensions.
        options.host.adapterRestricted=!w.interactive;
        if (w.interactive)
            options.display.reset=[&w](const auto& mode) { w.RequestDisplay(mode); };
        frontend.BindOptions(options);
        // Ordinary PC menu buttons leave Win32 capture alone. Taking it
        // on every press adds a mouse move when the next panel opens.
        host.captureOnPress=false;
    }
    ~FrontendWindow() {
        host.captureOnPress=true;
        if (GetCapture()==host.window) ReleaseCapture();
        frontend.Shutdown();
        if (ctx.ui.stack.Find("tutorial_dialog")) ctx.ui.stack.Remove("tutorial_dialog");
        options.prepareList={};
    }
    bool Ready() const { return ctx.launches.Pending() || !load.file.empty() || load.replay; }

    void Unavailable(const char* text) {
        if (!menu.active && !(campaign.menu && campaign.menu->visible)) menu.Activate(true);
        auto ok=frontend.mainHost.localize(nullptr,"dialog_ok");
        DialogRequest request;
        request.text=text;
        request.labels[0]=ok.empty()?"OK":ok.c_str();
        dialog.Show(request);
    }
    void BindMenus() {
        auto& main=frontend.mainHost;
        // This player has a local provider. Return to the menu for services
        // which have no active host instead of leaving a hidden main scene.
        main.external=[this](MainMenuAction,const auto&,auto*,const auto&) {
            Unavailable("Online services are unavailable in this local preview.");
            return true;
        };
        main.resume=[this] {
            if (load.panel.ContinueCampaign()) load.Collect();
            else if (!load.panel.LastError().empty()) Unavailable(load.panel.LastError().c_str());
            else Unavailable(frontend.mainHost.localize("save_load_menu","no_saves").c_str());
        };
        frontend.BindCampaign(campaignHost,campaign);
        campaignHost.play=campaignHost.backSound=PlayerAudio::Play;
        campaignHost.mainMenu=[this](bool show) {
            if (show && preview) preview->Stop();
            menu.Activate(show);
        };
        campaignHost.prepare=[this](ui::Element& e) {
            if (!painter.Prepare(e)) throw std::runtime_error(painter.Error());
        };
        auto enter=main.campaign;
        main.campaign=[this,enter](bool active) {
            if (active && !campaign.initialized) {
                campaign.Initialize();
                Require(campaign.menu && campaign.operationsPerFaction==6,"Campaign catalog");
                PrepareLayers(*campaign.menu,painter,ctx.L);
                if (auto* e=campaign.menu->Find("op_movie");e && background.control) {
                    preview=std::make_unique<ui::SceneMovie>(*e,&background.player);
                    campaignHost.preview=preview.get();
                }
            }
            enter(active);
            if (active) PrepareLayers(*campaign.menu,painter,ctx.L);
        };
        campaignHost.launch=[this] {
            if (!campaign.Launch()) Unavailable("The selected campaign mission could not start.");
        };
        main.savedGames=[this](int mode,bool campaign,bool show) {
            if (mode==1 && campaign) {
                if (!show) load.panel.Close();
                else if (!load.panel.OpenLoad(true)) Unavailable(load.panel.LastError().c_str());
            } else if (show) Unavailable("That save mode is unavailable in this session.");
        };
        main.showCredits=[this](bool show) {
            if (show && !background.credits) {
                menu.EndCredits();
                Unavailable("Could not open the credits movie.");
            }
        };
    }
    void BindDialog() {
        auto& main=frontend.mainHost;
        auto& launch=frontend.setupHost;
        prompts.load=main.load;
        prompts.remove=main.remove;
        prompts.unbind=main.unbind;
        prompts.focus=main.focus;
        prompts.focused=[this] { return ctx.ui.ticks.focus; };
        prompts.raise=[this](ui::Scene* scene) { ctx.ui.stack.Raise(scene); };
        prompts.bind=[this](const char* key,DialogAction action) {
            ctx.ui.actions.Bind(key,[this,action](auto&,const auto& event,const auto&) {
                return dialog.Dispatch(action,event);
            });
        };
        frontend.host.BindDialog(dialog);
        main.dialog=[this](const MainMenuDialog& message) {
            DialogRequest request;
            request.text=message.message.c_str();
            request.labels[0]=message.accept.c_str();
            if (!message.cancel.empty()) request.labels[1]=message.cancel.c_str();
            request.callbacks[0]=message.confirm;
            dialog.Show(request);
        };
        main.dialogVisible=launch.dialogVisible=[this] { return dialog.IsOpen(); };
        main.closeDialog=[this] { dialog.SetVisible(false); };
        main.exit=[this] { host.quit=true; };
        launch.dialog=[this](const DialogRequest& request) { dialog.Show(request); };
        launch.toggleDialog=[this](bool visible) { dialog.SetVisible(visible); };
    }
    void Open(bool test) {
        if (test) {
            Require(!IsWindowVisible(host.window),"Frontend test must be hidden");
            frontend.setupHost.random=[](int n) { return n?1%n:0; };
            frontend.sessionHost.random=[] { return 123u; };
            frontend.sessionHost.ticks=[] { return std::int64_t(20); };
            frontend.services.elapsedTicks=[] { return 1234u; };
        }
        if (!painter.Initialize(ctx.L)) throw std::runtime_error(painter.Error());
        options.prepareList=[this](ui::ListBox& list) {
            if (!painter.PrepareList(list)) throw std::runtime_error(painter.Error());
        };
        Require(frontend.Initialize(),"Opening the stock frontend");
        // The first popup fits itself before the list has ever been drawn.
        setup.optionList.element=setup.menu->Find("lb_option");
        if (!painter.PrepareList(setup.optionList)) throw std::runtime_error(painter.Error());
        if (!session.settings.Apply(ctx.L) && test) throw std::runtime_error("Title settings");
        if (!background.Open(frontend,session.textures.device,ctx.command,test)) {
            if (test) throw std::runtime_error("Title movie unavailable");
            std::fprintf(stderr,"Could not play FMV_FRONTEND.win.usm\n");
        }
        for (auto* scene:ctx.display.scenes) PrepareLayers(*scene,painter,ctx.L);
        std::printf("Frontend scenes %zu main %zu skirmish %zu\n",ctx.display.scenes.size(),
                    menu.menu->Layers().size(),setup.menu->Layers().size());
    }
    ui::Element* Hit(bool secondary=true) const {
        // The status bar owns the next button release (PC 0x9b74b6).
        // Mouse motion still goes to the control under the pointer (0x9b753b).
        if (auto* captured=ctx.ui.host.capture;captured && captured->kind!=ui::Kind::Bar) return captured;
        if (x<0 || y<0) return nullptr;
        if (dialog.IsOpen()) {
            auto* modal=dialog.Current();
            return modal?modal->Pick(x,y,secondary):nullptr;
        }
        if (frontend.customAI.open) return frontend.customAI.scene->Pick(x,y,secondary);
        if (frontend.exclusions.active) return frontend.exclusions.menu->Pick(x,y,secondary);
        return ui::PickSceneControl(ctx.display.scenes,x,y,secondary);
    }
    void Send(ui::Element* target,EMauiEventType type,int key=0,int steps=0) {
        if (!target) return;
        if (auto* list=frontend.List(*target))
            if (!painter.PrepareList(*list)) throw std::runtime_error(painter.Error());
        MauiEvent event;
        event.x=float(x);
        event.y=float(y);
        event.keyCode=key;
        event.type=type;
        event.wheelRotation=steps;
        event.wheelDelta=WHEEL_DELTA;
        frontend.Dispatch(*target,event);
        load.Collect();
    }
    void RefreshHover(bool secondary) {
        if (hover!=Hit(secondary)) {
            Send(hover,MET_MouseExit);
            hover=Hit(secondary);
            Send(hover,MET_MouseEnter);
        }
    }
    void Motion() {
        RefreshHover(true);
        Send(hover,MET_MouseMotion);
    }
    void Input(Window::Input e) {
        if (background.credits) {
            if (e.type==WM_MOUSELEAVE || (e.type==WM_MOUSEMOVE &&
                    (x!=short(LOWORD(e.point)) || y!=short(HIWORD(e.point))))) {
                Send(hover,MET_MouseExit);
                hover=nullptr;
                x=y=-1;
            }
            if (e.type==WM_KEYDOWN && (e.key==VK_ESCAPE || e.key==VK_SPACE || e.key==VK_RETURN) &&
                !(e.point&(1<<30))) background.EndCredits();
            return;
        }
        auto location=[&] {
            const int px=short(LOWORD(e.point)),py=short(HIWORD(e.point));
            const bool moved=px!=x || py!=y;
            x=px;
            y=py;
            RefreshHover(true);
            // Page clicks change the first row. A subsequent motion event
            // refreshes the highlighted row even at the same Y (0xb1d1d0).
            // A press alone does not begin a drag. A repeated position from
            // Windows must not set the status bar's release target (0xb25620).
            if (!moved && hover && hover->kind==ui::Kind::Bar) return;
            if (moved || (e.type==WM_MOUSEMOVE && !e.afterRelease) ||
                (hover && !hover->secondary && hover->kind!=ui::Kind::Scroll))
                Send(hover,MET_MouseMotion);
        };
        switch (e.type) {
        case WM_MOUSEMOVE:
            // A new panel may have a different control at the old point.
            // Re-pick it on a real motion message, including one with
            // unchanged coordinates. Only a dismissed list also needs the
            // synthetic move from releasing Win32 capture.
            if (pressed || ctx.ui.host.capture || x!=short(LOWORD(e.point)) || y!=short(HIWORD(e.point)) ||
                (hover && ((hover->kind==ui::Kind::List && !hover->visible) ||
                           (!e.afterRelease && (hover->kind==ui::Kind::Scroll || hover!=Hit())))))
                location();
            break;
        case WM_CANCELMODE:case WM_KILLFOCUS:case WM_CAPTURECHANGED:
            if (auto* captured=ctx.ui.host.capture) Send(captured,MET_ButtonRelease,button);
            if (pressed) {
                pressed->buttonPressed=false;
                Send(pressed,MET_MouseExit);
            }
            if (hover==pressed) hover=nullptr;
            pressed=nullptr;
            button=0;
            break;
        case WM_MOUSELEAVE:
            if (auto* bar=ctx.ui.host.capture;bar && bar->kind==ui::Kind::Bar) {
                bar->buttonPressed=false;
                ctx.ui.host.capture=nullptr;
            }
            if (!ctx.ui.host.capture) {
                // An ordinary click may end outside the window. A surviving
                // button press must not turn into a click on re-entry.
                if (pressed) pressed->buttonPressed=false;
                pressed=nullptr;
                button=0;
                x=y=-1;
                Motion();
            }
            break;
        case WM_MOUSEWHEEL: {
            // Maui sends a single rotation, in client coordinates, to the
            // control below any secondary scrollbar or arrow.
            POINT p{short(LOWORD(e.point)),short(HIWORD(e.point))};
            if (!ScreenToClient(host.window,&p)) break;
            x=p.x;
            y=p.y;
            RefreshHover(false);
            if (auto delta=short(HIWORD(e.key))) Send(hover,MET_WheelRotation,0,delta);
            break;
        }
        case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:case WM_RBUTTONDOWN:case WM_RBUTTONDBLCLK:
            location();
            button=e.type==WM_LBUTTONDOWN || e.type==WM_LBUTTONDBLCLK?1:2;
            pressed=Hit();
            Send(pressed,e.type==WM_LBUTTONDOWN || e.type==WM_RBUTTONDOWN?
                         MET_ButtonPress:MET_ButtonDClick,button);
            break;
        case WM_LBUTTONUP:case WM_RBUTTONUP:
            location();
            if (auto* captured=ctx.ui.host.capture) Send(captured,MET_ButtonRelease,e.type==WM_LBUTTONUP?1:2);
            else if (pressed && button==(e.type==WM_LBUTTONUP?1:2) && pressed==Hit())
                Send(pressed,MET_ButtonRelease,button);
            pressed=nullptr;
            button=0;
            break;
        case WM_KEYDOWN:
            // On PC the menu buttons own back and confirmation. Escape
            // still skips credits above. It does not dismiss these scenes.
            if (auto* hit=Hit();hit && frontend.List(*hit)) {
                int code=0;
                switch (e.key) {
                case VK_UP:code=0x13d;break;
                case VK_DOWN:code=0x13f;break;
                case VK_PRIOR:code=0x138;break;
                case VK_NEXT:code=0x139;break;
                case VK_HOME:code=0x13b;break;
                case VK_END:code=0x13a;break;
                }
                if (code) Send(hit,MET_Char,code);
            }
            break;
        }
    }
    void Poll() {
        host.Poll();
        for (auto event:host.events) {
            if (host.quit || Ready()) break;
            Input(event);
        }
        host.events.clear();
        // A status bar keeps the release in the scene, without taking
        // Windows capture. Scroll thumbs still track a drag outside the frame.
        auto* captured=ctx.ui.host.capture;
        if (captured && captured->kind!=ui::Kind::Bar && !host.quit && IsWindowVisible(host.window) &&
            GetCapture()!=host.window)
            SetCapture(host.window);
    }
    void Tick(float elapsed) {
        frontend.Update(elapsed);
        MenuPreferences::Flush(ctx.prefs);
        session.dialog.sounds.Tick();
        PlayerAudio::Pump("title",elapsed);
        dialog.Update(elapsed);
        background.Update();
        if (preview && campaign.menu && campaign.menu->visible) preview->Update();
        Require(lua_gettop(ctx.L)==0,"Frontend Lua stack");
    }
    void Draw(const char* suffix=nullptr) {
        if (!suffix || !path) return DrawFrame(suffix);
        auto previous=background.draws;
        try { DrawFrame(suffix); }
        catch (const terrainframe::CaptureInterrupted&) {
            // The display can change between Test and GetRenderTargetData.
            // All references to the old back buffer must unwind before Poll.
            background.draws=previous;
            DrawFrame(suffix);
        }
    }
    void DrawFrame(const char* suffix) {
        if (suffix && path && host.renderer.Test()!=gal::DeviceStatus::Ready) {
            // The hidden movie clock can advance many frames between polls.
            // A reset blanks the planes until the next normal worker upload.
            host.Poll();
            if (background.credits) background.TestFrames(1);
            if (preview && preview->playing) background.Advance(*preview,1);
        }
        if (suffix && path) background.RestoreFirstTestFrame();
        auto& r=host.renderer;
        r.SetViewport({0,0,width,height,0,1});
        r.Clear(true,false,false,0xff000000,1,0);
        r.BeginScene();
        ui::ScenePainter::State state{int(width),int(height),hover,pressed,{},{}};
        state.list=[this](const ui::Element& e) { return frontend.List(e); };
        state.surface=[this](const ui::Element& e) {
            if (preview && &preview->node==&e) {
                if (preview->playing) preview->Draw(overlay.Primitives());
                return true;
            }
            return background.Draw(overlay.Primitives(),e);
        };
        bool ok=painter.Draw(overlay.Primitives(),ctx.display,0,state);
        r.EndScene();
        r.GetPipelineState()->ClearTextures();
        if (!ok) throw std::runtime_error(painter.Error());
        if (suffix && path) {
            std::printf("Frontend %s images %u labels %u\n",suffix,painter.Images(),painter.Labels());
            Readback(r,r.GetHeadOutput(0).colors[0],(std::string(path)+suffix).c_str());
        }
        r.Present(0);
    }
    // Send the same window messages as a user click. A missing control
    // must fail this test instead of silently calling its action by name.
    void ClickAt(ui::Element& target,int px,int py) {
        auto point=MAKELPARAM(px,py);
        host.Post(WM_MOUSEMOVE,0,point);
        Poll();
        auto* hit=Hit();
        std::printf("Menu click %s (%d,%d) hit %s\n",target.name.c_str(),px,py,
                    hit?hit->name.c_str():"none");
        Require(hit==&target,"Menu hit test");
        host.Post(WM_LBUTTONDOWN,MK_LBUTTON,point);
        host.Post(WM_LBUTTONUP,0,point);
        host.Post(WM_CAPTURECHANGED);
        Poll();
        Tick(1.f/60);
    }
    void Click(ui::Scene* scene,const char* name) {
        Require(scene && scene->visible && scene->active,"Menu is not active");
        auto* e=scene->Find(name);
        if (!e || !e->visible || !e->enabled) throw std::runtime_error(std::string("Unavailable menu item ")+name);
        ClickAt(*e,(e->rect.x0+e->rect.x1)/2,(e->rect.y0+e->rect.y1)/2);
    }
    void Pick(ui::ListBox& list,int row) {
        Require(list.element && list.element->visible && row>=0 && row<list.Count(),"Visible list item");
        Require(painter.PrepareList(list) && list.font,"List font");
        auto& r=list.element->rect;
        int y=int(r.y0+(row-int(list.first)+.5f)*(list.font->height+list.Leading()));
        Require(list.Row(float(y))==row,"List row coordinates");
        ClickAt(*list.element,r.x0+6,y);
    }
    void PostWheel(int x,int y,int rotation) {
        POINT p{x,y};
        Require(ClientToScreen(host.window,&p)!=0,"Map wheel coordinates");
        host.Post(WM_MOUSEWHEEL,MAKEWPARAM(0,rotation),MAKELPARAM(p.x,p.y));
    }
    void ScrollMaps() {
        auto* target=setup.menu->Find("mapsel_scrollbar");
        auto& list=setup.mapList;
        Require(target && list.element && painter.PrepareList(list),"Stock map scrollbar");
        auto& bar=target->style.widget.Scroll();
        auto count=unsigned(list.Count());
        auto visible=list.Visible();
        Require(bar.target==list.element && visible>1 && visible<count && !list.first,"Map pages");
        const auto& r=target->rect;
        const int cx=(r.x0+r.x1)/2;
        const auto first=MAKELPARAM(cx,r.y0+2),last=MAKELPARAM(cx,r.y1-2);
        host.Post(WM_MOUSEMOVE,0,first);
        PostWheel(cx,r.y0+2,-6*WHEEL_DELTA);
        Poll();
        Require(list.first==1,"A multi-detent menu wheel message scrolls one row");
        PostWheel(cx,r.y0+2,WHEEL_DELTA);
        host.Post(WM_LBUTTONDOWN,MK_LBUTTON,first);
        Poll();
        Require(!list.first && ctx.ui.host.capture==target && bar.dragging,"Map thumb capture");
        auto outside=MAKELPARAM(r.x1+16,r.y1+50);
        host.Post(WM_MOUSEMOVE,MK_LBUTTON,outside);
        host.Post(WM_LBUTTONUP,0,outside);
        host.Post(WM_CAPTURECHANGED);
        Poll();
        Require(list.first==count-visible && !ctx.ui.host.capture && !bar.dragging,"Map thumb release");
        Pick(list,int(count)-1);
        Require(setup.map==&ctx.maps.Maps().back(),"Last map click");
        Draw(".last.png");
        host.Post(WM_MOUSEMOVE,0,last);
        host.Post(WM_LBUTTONDOWN,MK_LBUTTON,last);
        host.Post(WM_MOUSEMOVE,MK_LBUTTON,first);
        host.Post(WM_LBUTTONUP,0,first);
        Poll();
        Require(!list.first && !ctx.ui.host.capture,"Map list top");
        const int beforePage=list.Row(float(r.y1-4));
        ClickAt(*target,cx,r.y1-4);
        Require(list.first==visible,"Menu page down");
        Require(beforePage>=0 && list.hover==beforePage,"Map track keeps the hovered row on release");
        host.Post(WM_MOUSEMOVE,0,MAKELPARAM(cx,r.y1-4));
        Poll();
        Require(list.hover==list.Row(float(r.y1-4)) && list.hover!=beforePage,
                "Motion at the same track position highlights the new row");
        ClickAt(*target,cx,r.y0+2);
        Require(!list.first,"Menu page up");
        std::printf("Menu wheel, drag and page passed %u of %u visible\n",visible,count);
    }
    void ExerciseReplay(bool dlc) {
        Require(menu.active && !setup.active && !host.quit,"Replay title");
        Tick(1.f/60);
        if (dlc && !session.SkirmishDLC()) Click(menu.menu,"b_DLC");
        Require(session.SkirmishDLC()==dlc,"Replay title mode");
        Draw(".main.png");
        Click(menu.menu,"rb_extras");
        Click(menu.menu,"rb_replays");
        Require(load.panel.Visible() && !dialog.IsOpen(),"Replay browser");
        auto* items=load.Control("lb_manager");
        auto* rows=items?frontend.List(*items):nullptr;
        Require(rows && rows->Count()>=1,"Replay list");
        auto bad=std::find(rows->items.begin(),rows->items.end(),"MissingMap");
        if (bad!=rows->items.end()) {
            int index=int(bad-rows->items.begin());
            Pick(*rows,index);
            Click(load.panel.Current(),"b_01");
            Require(dialog.IsOpen() && load.panel.Visible() && !Ready() &&
                    rows->Selected()==index && !load.panel.LastError().empty(),
                    "Keep an unavailable replay in the browser");
            Click(dialog.Current(),"b_1_1");
            Require(!dialog.IsOpen() && load.panel.Visible() && !Ready() &&
                    rows->Selected()==index,"Dismiss unavailable replay warning");
            std::puts("Missing map kept replay list");
        }
        auto row=std::find(rows->items.begin(),rows->items.end(),"Battle");
        Require(row!=rows->items.end(),"Battle recording missing");
        Pick(*rows,int(row-rows->items.begin()));
        Draw(".browser.png");
        Click(load.panel.Current(),"b_01");
        Require(!load.panel.Visible() && load.replay && load.replay->beats>0 &&
                load.file.empty() && !ctx.launches.Pending() && !IsWindowVisible(host.window),
                "Title replay selection");
        std::printf("Title replay %u ticks\n",load.replay->beats);
    }
    void ExerciseLoad(const std::string& expected,bool mission=false,bool resume=false) {
        Require(menu.active && !setup.active && !host.quit,"Return to title");
        Tick(1.f/60);
        Draw(".return.png");
        Click(menu.menu,mission?"rb_campaign":"rb_skirmish");
        if (resume) {
            Click(menu.menu,"rb_continue");
            Require(!load.panel.Visible() && !dialog.IsOpen() && load.file==expected && load.prepared,
                    "Continue latest operation");
            std::printf("Title continued %s\n",load.file.c_str());
            return;
        }
        Click(menu.menu,mission?"rb_loadsavedcampaign":"rb_loadsavedgame");
        Require(load.panel.Visible() && !dialog.IsOpen(),"Title Load Game");
        auto* items=load.Control("lb_manager");
        auto* rows=items?frontend.List(*items):nullptr;
        bool imported=mission?expected=="PC mission.SC2SaveGame":expected=="PC skirmish.SC2SkirmishSaveGame";
        const bool single=imported || (!mission && session.SkirmishDLC());
        Require(rows && rows->Count()==(single?1:2),"Title save list");
        int row=single?0:1;
        if (!mission && !single) {
            int bad=rows->items[0]=="MissingLaunch"?0:1;
            Require(rows->items[bad]=="MissingLaunch","Missing launch row");
            Pick(*rows,bad);
            Click(load.panel.Current(),"b_01");
            Require(dialog.IsOpen() && load.panel.Visible() && rows->Selected()==bad && !Ready() &&
                    !load.prepared && load.panel.LastError().find("MissingLaunch")!=std::string::npos,
                    "Reject invalid title save in place");
            Click(dialog.Current(),"b_1_1");
            Require(!dialog.IsOpen() && load.panel.Visible() && rows->Selected()==bad,"Return to title save list");
            std::puts("Bad save kept title save list");
            row=1-bad;
        }
        auto suffix=imported?(mission?".SC2SaveGame":".SC2SkirmishSaveGame"):".sav";
        Require(rows->items[row]+suffix==expected,"Save list order");
        Pick(*rows,row);
        Draw(".load.png");
        Click(load.panel.Current(),"b_01");
        Require(!load.panel.Visible() && load.file==expected && load.prepared &&
                !IsWindowVisible(host.window),
                "Local save selected in title menu");
        std::printf("Title selected %s\n",load.file.c_str());
    }
    void ClickAction(ui::Scene& scene,const char* action,const char* arg=nullptr) {
        for (auto* e:scene.Layers()) if (e->visible && e->enabled)
            for (auto& group:e->events) for (auto& a:group.second)
                if (a.name==action && (!arg || a.argument==arg)) {
                    ClickAt(*e,(e->rect.x0+e->rect.x1)/2,(e->rect.y0+e->rect.y1)/2);
                    return;
                }
        throw std::runtime_error(std::string("Missing campaign action ")+action);
    }
    void OpenCampaign() {
        Click(menu.menu,"rb_campaign");
        Click(menu.menu,"rb_selectcampaign");
        Require(!menu.active && !dialog.IsOpen() && campaign.menu && campaign.menu->visible &&
                campaign.operation=="SC2_CA_U01","Campaign menu");
        auto* title=campaign.menu->Find("t_op_title");
        Require(title && title->style.text=="Prime Target","Campaign mission title");
        auto* active=campaign.menu->Find("progress_sc2_ca_u01");
        Require(active && active->style.textures[8]==active->style.textures[0] &&
                active->style.textures[0].find("/progress_at.dds")!=std::string::npos,
                "Active operation marker before moving the mouse");
        std::printf("Campaign mission %s title %s difficulty %d skip %d\n",
                    campaign.operation.c_str(),title->style.text.c_str(),campaign.difficulty,int(campaign.skipNIS));
        Draw(".campaign.png");
        Require(preview && preview->playing && preview->player && preview->player->IsLoaded() &&
                preview->path=="/movies/UEF_Campaign","Campaign menu movie");
        auto& stream=*preview->player;
        std::printf("Campaign preview %s %dx%d %d frames %.3f fps\n",preview->path.c_str(),
                    stream.Width(),stream.Height(),stream.GetNumFrames(),double(stream.GetFrameRate()));
        background.Advance(*preview,60);
        Draw(".campaign_motion.png");
    }
    void ExerciseTutorial() {
        Require(menu.active && !setup.active && !IsWindowVisible(host.window),"Hidden tutorial title");
        Tick(1.f/60);
        Draw(".main.png");
        Click(menu.menu,"rb_campaign");
        Draw(".choices.png");
        Click(menu.menu,"rb_tutorial");
        Require(Ready() && !host.quit && !dialog.IsOpen(),"Tutorial launch queue");
        library.Verify();
    }
    void ExerciseCampaign(bool skip) {
        Require(menu.active && !setup.active,"Main menu at startup");
        Tick(1.f/60);
        Draw(".main.png");
        OpenCampaign();
        auto& screen=*campaign.menu;
        int level=campaign.difficulty;
        ClickAction(screen,"CampaignToggleDifficulty");
        Require(level!=campaign.difficulty,"Campaign difficulty");
        for (int i=0;i<3 && campaign.difficulty!=level;++i) ClickAction(screen,"CampaignToggleDifficulty");
        Require(level==campaign.difficulty,"Campaign difficulty cycle");
        if (campaign.skipNIS!=skip) ClickAction(screen,"SkipNisToggle");
        Require(campaign.skipNIS==skip,"Campaign skip option");
        Draw(".start.png");
        ClickAction(screen,"StartSelectedCampaignOp");
        Require(Ready() && !screen.visible && !host.quit && !IsWindowVisible(host.window),
                "Campaign launch queue");
        library.Verify();
    }
    void ExerciseProfile(bool read) {
        Open(true);
        Tick(1.f/60);
        Require(ctx.prefs.HasFile() && menu.active && !Ready() && !IsWindowVisible(host.window),
                "Hidden local profile");
        auto& settings=options.menu;
        auto wheel=[&] {
            for (auto& item:settings.values)
                if (item.key=="wheel_sensitivity") return int(item.number);
            throw std::runtime_error("Missing wheel option");
        };
        Click(menu.menu,"rb_options");
        Click(settings.menu,"btn_controls");
        Require(settings.active && wheel()==(read?45:40) &&
                std::fabs(CameraList::Get().Defaults().settings.zoomAmount-wheel()*.01f)<.0001f,
                "Title wheel from local profile");
        Draw(read?".reopened.png":".before.png");
        Click(settings.menu,"controls_1_rightarr");
        Require(wheel()==(read?50:45),"Title wheel step");
        // The dropdown is populated by options.lua. Use its values to
        // locate the actual on/off rows in this language.
        Click(settings.menu,"btn_interface");
        auto tip=std::find_if(settings.values.begin(),settings.values.end(),
                              [](const auto& option) { return option.key=="tooltips"; });
        Require(tip!=settings.values.end() && tip->choices.size()==2 && tip->index>=0 &&
                tip->index<2 && tip->choices[tip->index].flag==!read &&
                session.settings.hud.tipsEnabled==!read,"Title tooltip setting");
        Click(settings.menu,"interface_11_btn");
        Require(settings.dropdownOwner && settings.list && settings.list->visible,
                "Display Tooltips dropdown");
        auto* list=frontend.List(*settings.list);
        Require(list && list->Count()==2,"Display Tooltips choices");
        Pick(*list,1-tip->index);
        Require(!settings.dropdownOwner && tip->index>=0 && tip->index<2 &&
                tip->choices[tip->index].flag==read,"Display Tooltips new selection");
        // Use the actual device choices in the advanced menu and read
        // the result in a separate process after cancelling a second edit.
        Click(settings.menu,"btn_video");
        auto primary=std::find_if(settings.values.begin(),settings.values.end(),
                                  [](const auto& option) { return option.key=="primary_adapter"; });
        Require(primary!=settings.values.end() && primary->HasValue() &&
                primary->choices.front().key=="windowed","Primary adapter choices");
        std::string resolution="windowed";
        if (primary->choices.size()>1) {
            resolution=primary->choices[1].key;
            Require(primary->choices[primary->index].key==(read?resolution:"windowed"),
                    "Primary adapter selected mode");
            Click(settings.menu,"video_1_btn");
            auto* modes=settings.list?frontend.List(*settings.list):nullptr;
            Require(settings.dropdownOwner && modes && modes->Count()==int(primary->choices.size()),
                    "Primary adapter list");
            Pick(*modes,read?0:1);
            Require(!settings.dropdownOwner && primary->index==(read?0:1),"Primary adapter edit");
        }
        Click(settings.menu,"video_5_btn");
        auto toggle=[&](const char* key,const char* control,int before,int after) {
            auto value=std::find_if(settings.values.begin(),settings.values.end(),
                                    [&](const auto& v) { return v.key==key; });
            Require(value!=settings.values.end() && value->index>=0 &&
                    size_t(value->index)<value->choices.size() &&
                    value->choices[value->index].number==before,std::string("Title display option ")+key);
            auto row=std::find_if(value->choices.begin(),value->choices.end(),
                                  [&](const auto& c) { return c.number==after; });
            Require(row!=value->choices.end(),"Available display mode");
            Click(settings.advanced,control);
            Require(settings.dropdownOwner && settings.list && settings.list->visible,"Video dropdown");
            auto* choices=frontend.List(*settings.list);
            Require(choices && choices->Count()==int(value->choices.size()),"Video choices");
            Pick(*choices,int(row-value->choices.begin()));
            Require(!settings.dropdownOwner && value->index==int(row-value->choices.begin()),"Video selection");
        };
        const auto& supported=host.renderer.GetContext().GetHead(0).samples;
        int aa=0;
        if (!supported.empty()) {
            aa=int((supported.front().type<<5)|supported.front().quality);
            toggle("antialiasing","videoadv_5_btn",read?aa:0,read?0:aa);
        }
        toggle("vsync","videoadv_7_btn",read?0:1,read?1:0);
        host.Post(WM_KEYDOWN,VK_ESCAPE);
        Poll();
        Tick(1.f/60);
        Require(settings.advanced->visible,"Escape leaves advanced video open");
        Click(settings.advanced,"b_accept");
        Click(settings.menu,read?"b_cancel":"b_accept");
        Tick(1.f/60);
        if (!read && resolution!="windowed") {
            Require(dialog.IsOpen(),"Change resolution on restart");
            Click(dialog.Current(),"b_1_1");
        }
        Require(ctx.prefs.ReadString("profile.profiles.1.options.primary_adapter","")==resolution,
                "Saved primary display mode");
        std::printf("Local profile retained primary adapter %s\n",resolution.c_str());
        Require(!settings.active && !dialog.IsOpen() && menu.active &&
                ctx.prefs.ReadInt("profile.profiles.1.options.wheel_sensitivity",-1)==45 &&
                std::fabs(CameraList::Get().Defaults().settings.zoomAmount-.45f)<.0001f &&
                !session.settings.hud.tipsEnabled &&
                !ctx.prefs.ReadBool("profile.profiles.1.options.tooltips",true) &&
                !ctx.prefs.SavePending() && !lua_gettop(ctx.L),"Local title settings");
        Require(ctx.prefs.ReadInt("profile.profiles.1.options.vsync",-1)==0 &&
                ctx.prefs.ReadInt("profile.profiles.1.options.antialiasing",-1)==aa,"Saved display options");
        std::printf("Local profile retained VSync 0 sampling %d\n",aa);
        std::puts("Local profile retained Display Tooltips off");
        std::printf("Local profile %s wheel 45\n",read?"reopened and cancelled":"accepted");
        if (session.packs.Contains(4)) {
            auto* mark=menu.menu->Find("DLC_check");
            Require(mark && mark->visible==read && session.SkirmishDLC()==read,
                    "Initial DLC checkbox from disk");
            if (!read) Click(menu.menu,"b_DLC");
            Require(mark->visible && session.SkirmishDLC(),"DLC checkbox in player profile");
            std::printf("DLC profile %s enabled\n",read?"reopened":"saved");
        }
        // Backing out of a skirmish writes the profile object without
        // requesting a frame save. Reopen from disk before testing it.
        Click(menu.menu,"rb_skirmish");
        Click(menu.menu,"rb_creategame");
        Require(setup.active && setup.loaded && ctx.maps.Maps().size()>1,"Profile skirmish lobby");
        auto* victory=setup.FindOption("Victory");
        Require(victory && victory->index && victory->values.size()>1,"Profile victory choices");
        const auto map=ctx.maps.Maps()[1].id;
        const auto rule=victory->values[1].key;
        if (!read) {
            Require(setup.map && setup.map->id!=map && victory->selected!=1,"Fresh lobby selections");
            Pick(setup.mapList,1);
            auto control="opt"+std::to_string(victory->index)+"_btn";
            Click(setup.menu,control.c_str());
            const auto& list=setup.optionList;
            Require(list.element && list.font && list.element->rect.y1-list.element->rect.y0==
                    int(double(list.items.size())*list.font->height+list.Leading()),
                    "First victory dropdown fits its choices");
            Pick(setup.optionList,1);
        }
        Require(setup.map && setup.map->id==map && victory->selected==1,
                read?"Reopen saved map and victory rule":"Change map and victory rule");
        Click(setup.menu,"btn_back");
        Require(menu.active && !setup.active && !ctx.prefs.SavePending() &&
                ctx.prefs.ReadString("profile.profiles.1.options.LastScenario","")==map &&
                ctx.prefs.ReadString("profile.profiles.1.options.Victory","")==rule,
                "Skirmish choices at title close");
        std::printf("Local lobby %s map %s victory %s\n",read?"reopened":"selected",map.c_str(),rule.c_str());
        library.Verify();
        background.Close(frontend);
        frontend.Shutdown();
        if (read && session.packs.Contains(4)) {
            const char* command[]={"--frontend","/map","SC2_D1_001","/seed","73531","/playerlimit","2"};
            Require(session.startup.Begin(int(std::size(command)),command,load,session.SkirmishDLC()),"Direct DLC map");
            auto game=ctx.launches.Take();
            Require(game && game->mInfo && game->mInfo->AsNew() &&
                    LocalSaveSlots::MatchesMods(game->mInfo->mScenarioMods,true),
                    "DLC active for direct launch");
            std::puts("DLC profile applied to a direct map");
        }
    }
    void ExerciseProgress() {
        Open(true);
        Tick(1.f/60);
        Require(ctx.prefs.HasFile() && menu.active && !Ready() && !IsWindowVisible(host.window),
                "Cold campaign profile");
        Click(menu.menu,"rb_campaign");
        Click(menu.menu,"rb_selectcampaign");
        Require(campaign.menu && campaign.menu->visible && !dialog.IsOpen() &&
                campaign.completed.count("SC2_CA_U02") && !campaign.completed.count("SC2_CA_U03"),
                "Cold campaign progress");
        auto* next=campaign.menu->Find("progress_sc2_ca_u02");
        auto* locked=campaign.menu->Find("progress_sc2_ca_u03");
        Require(next && next->enabled && locked && !locked->enabled,"Cold campaign mission buttons");
        ctx.Script(R"lua(
            local op=import('/lua/user/prefs.lua').GetCurrentProfile().campaign.UEF.SC2_CA_U01
            assert(op.success and op.allPrimary and op[2].ScoreSummary.OverallPoints>0)
        )lua");
        Draw(".unlocked.png");
        std::puts("Local campaign reopened with Prime Target won, Off Base available and U03 locked");
        library.Verify();
        campaignHost.preview=nullptr;
        preview.reset();
        background.Close(frontend);
        frontend.Shutdown();
    }
    void CheckOptions() {
        auto& settings=options.menu;
        auto key=[&] { host.Post(WM_KEYDOWN,VK_ESCAPE);Poll();Tick(1.f/60); };
        Click(menu.menu,"rb_options");
        Require(menu.active && !dialog.IsOpen() && settings.active && settings.values.size()==51,
                "Title options catalog");
        Click(settings.menu,"btn_controls");
        std::vector<std::string> slider;
        auto priorPlay=std::move(ctx.ui.builtins.play);
        ctx.ui.builtins.play=[&slider](const char* cue) { slider.emplace_back(cue);return true; };
        Click(settings.menu,"controls_1_rightarr");
        ctx.ui.builtins.play=std::move(priorPlay);
        Require(slider==std::vector<std::string>{
            "SC2/SC2/Interface/Options/snd_UI_PC_OPTIONS_Arrow_Highlight",
            "SC2/SC2/Interface/XBOX360/Skirmish/snd_UI_360_Skirmish_Generic_Select",
            "SC2/SC2/Interface/Options/snd_UI_PC_OPTIONS_Arrow_Select"},
            "Slider highlight, change and arrow selection sounds");
        Draw(".controls.png");
        {
            auto* bar=settings.menu->Find("controls_1_statusbar");
            Require(bar && bar->kind==ui::Kind::Bar,"Controls status bar");
            auto bounds=bar->rect;
            auto at=[&](int percent) {
                return MAKELPARAM(bounds.x0+(bounds.x1-bounds.x0)*percent/100,(bounds.y0+bounds.y1)/2);
            };
            // Press, drag inside, move off the right edge. The original
            // changes the value only for motion delivered inside the bar.
            host.Post(WM_MOUSEMOVE,0,at(50));
            host.Post(WM_LBUTTONDOWN,MK_LBUTTON,at(50));
            host.Post(WM_MOUSEMOVE,MK_LBUTTON,at(50));
            Poll();
            Require(pressed==bar && bar->buttonPressed && !ctx.ui.host.capture,
                    "Stationary bar press does not start a drag");
            host.Post(WM_MOUSEMOVE,MK_LBUTTON,at(25));
            Poll();
            const float partial=bar->style.fill;
            Require(ctx.ui.host.capture==bar && partial>.2f && partial<.3f,"Slider drag in bounds");
            host.Post(WM_MOUSEMOVE,MK_LBUTTON,at(140));
            Poll();
            Require(Hit()!=bar && ctx.ui.host.capture==bar && bar->style.fill==partial,
                    "Slider outside motion keeps last value");
            host.Post(WM_LBUTTONUP,0,at(140));
            Poll();
            const float chosen=bar->style.fill;
            host.Post(WM_MOUSEMOVE,0,at(65));
            Poll();
            Require(!ctx.ui.host.capture && !bar->buttonPressed && !pressed &&
                    chosen<.5f && bar->style.fill==chosen,"Slider outside release ends drag");
        }
        Click(settings.menu,"controls_2_btn");
        Require(settings.dropdownOwner && settings.list && settings.list->visible,"Control choices");
        Draw(".choices.png");
        key();
        Require(settings.dropdownOwner && settings.active,"Escape leaves options dropdown open");
        // Use the same empty area of the blue panel as the PC input trace.
        auto* backdrop=settings.menu->Find("blue_overlay");
        Require(backdrop,"Options panel backdrop");
        ClickAt(*backdrop,int(width)/2-129,int(height)/2+104);
        Require(settings.dropdownOwner && settings.active,"Options panel leaves the dropdown open");
        Click(settings.menu,"controls_2_btn");
        Require(!settings.dropdownOwner && settings.active,"Second press closes options dropdown");
        Click(settings.menu,"controls_4_btn");
        Require(settings.BindingsVisible() && settings.keyCount>12,"Key bindings");
        Draw(".bindings.png");
        Click(settings.layout,"scrollbar_down");
        Require(settings.keyOffset==1,"Scroll key bindings");
        key();
        Require(settings.BindingsVisible(),"Escape leaves key bindings open");
        Click(settings.layout,"b_ok");
        Require(!settings.BindingsVisible() && settings.active,"Close key bindings");
        Click(settings.menu,"btn_interface");
        Require(settings.tabs[1]->visible,"Interface options");
        Draw(".interface.png");
        Click(settings.menu,"btn_sound");
        Require(settings.tabs[2]->visible,"Sound options");
        Draw(".sound.png");
        Click(settings.menu,"btn_video");
        Require(settings.tabs[3]->visible,"Video options");
        Draw(".video.png");
        {
            auto* advanced=settings.menu->Find("video_5_btn");
            Require(advanced,"Advanced video button");
            auto& area=advanced->rect;
            auto at=MAKELPARAM((area.x0+area.x1)/2,(area.y0+area.y1)/2);
            host.Post(WM_MOUSEMOVE,0,at);
            host.Post(WM_LBUTTONDOWN,MK_LBUTTON,at);
            Poll();
            Require(pressed==advanced && advanced->buttonPressed && !ctx.ui.host.capture,
                    "Ordinary menu press");
            host.Post(WM_MOUSELEAVE);
            host.Post(WM_MOUSEMOVE,0,at);
            host.Post(WM_LBUTTONUP,0,at);
            Poll();
            Require(!pressed && !advanced->buttonPressed && settings.menu->visible &&
                    !settings.advanced->visible,"Returning after leaving a pressed menu button");
        }
        Click(settings.menu,"video_5_btn");
        Require(settings.advanced->visible && !settings.menu->visible,"Advanced video");
        // Opening this panel puts an advanced setting under the button.
        // An ordinary mouse message at this same point must enter that row.
        auto* revealed=Hit();
        Require(revealed && revealed->name.find("videoadv_")==0,"Exposed advanced setting");
        host.Post(WM_MOUSEMOVE,0,MAKELPARAM(x,y));
        host.Post(WM_MOUSEMOVE,0,MAKELPARAM(x,y));
        Poll();
        Require(hover==revealed,"Advanced video stationary rollover");
        Draw(".advanced.png");
        Click(settings.advanced,"videoadv_1_btn");
        Require(settings.list && settings.list->visible && settings.dropdownOwner,
                "Model quality dropdown");
        auto& edge=settings.list->rect;
        auto point=MAKELPARAM((edge.x0+edge.x1)/2,edge.y0-1);
        host.Post(WM_MOUSEMOVE,0,point);
        Poll();
        auto* border=Hit();
        Require(border && ui::ListBox::InputTarget(border)==settings.list,
                "Model quality list frame");
        host.Post(WM_LBUTTONDOWN,MK_LBUTTON,point);
        host.Post(WM_LBUTTONUP,0,point);
        Poll();
        Require(!settings.dropdownOwner,"Dropdown frame picks first entry");
        key();
        Require(settings.advanced->visible,"Advanced video remains open on Escape");
        Click(settings.advanced,"b_accept");
        Require(settings.menu->visible && !settings.advanced->visible,"Exit advanced video");
        Click(settings.menu,"b_cancel");
        Require(!settings.active && menu.active && !dialog.IsOpen(),"Cancel options");
        std::printf("Title options %zu values %d key bindings and all tabs passed\n",
                    settings.values.size(),settings.keyCount);
    }
    void CheckExtras() {
        background.TestFrames(15);
        Draw(".motion.png");
        OpenCampaign();
        ClickAction(*campaign.menu,"CampaignToMainMenu");
        Require(menu.active && !campaign.menu->visible,"Return from campaign menu");
        Click(menu.menu,"rb_multiplayer");
        auto* quick=menu.menu->Find("rb_quickmatch");
        Click(menu.menu,quick && quick->visible && quick->enabled?"rb_quickmatch":"rb_joingame");
        Require(menu.active && dialog.IsOpen(),"Offline callback");
        Click(dialog.Current(),"b_1_1");
        CheckOptions();
        Click(menu.menu,"rb_extras");
        Click(menu.menu,"rb_credits");
        Require(background.credits && !menu.active,"Credits playback");
        background.TestFrames(150);
        Draw(".credits.png");
        host.Post(WM_KEYDOWN,VK_ESCAPE);
        Poll();
        Require(!background.credits && menu.active && !dialog.IsOpen(),"Leave credits");
        background.TestFrames(2);
        Click(menu.menu,"rb_skirmish");
        Click(menu.menu,"rb_loadsavedgame");
        Require(load.panel.Visible(),"File manager at title");
        host.Post(WM_KEYDOWN,VK_ESCAPE);
        Poll();
        Require(load.panel.Visible() && !Ready(),"Escape leaves the file manager open");
        Click(load.panel.Current(),"b_03");
        Require(menu.active && !load.panel.Visible() && !Ready(),"Cancel title load");
        std::printf("Menu movie frames, credits, return and load cancel passed\n");
    }
    void ClickBackdrop() {
        auto point=MAKELPARAM(int(width)/2-438,int(height)/2+187);
        host.Post(WM_MOUSEMOVE,0,point);
        host.Post(WM_LBUTTONDOWN,MK_LBUTTON,point);
        host.Post(WM_LBUTTONUP,0,point);
        host.Post(WM_CAPTURECHANGED);
        Poll();
        Tick(1.f/60);
    }
    void CheckResize() {
        Require(!IsWindowVisible(host.window),"Hidden resize check");
        auto style=GetWindowLongPtrW(host.window,GWL_STYLE);
        Require((style&WS_OVERLAPPEDWINDOW)==WS_OVERLAPPEDWINDOW,"Resizable player frame");
        MINMAXINFO limits{};
        SendMessageW(host.window,WM_GETMINMAXINFO,0,reinterpret_cast<LPARAM>(&limits));
        Require(limits.ptMinTrackSize.x==1024 && limits.ptMinTrackSize.y==768,"PC minimum frame");
        auto check=[&](int w,int h) {
            auto rect=host.clientDisplay.clientSize();
            D3DPRESENT_PARAMETERS swap{};
            Require(host.ReadPresentation(swap) && swap.Windowed &&
                    int(swap.BackBufferWidth)==w && int(swap.BackBufferHeight)==h &&
                    rect.width==w && rect.height==h && int(width)==w && int(height)==h &&
                    ctx.ui.host.width==w && ctx.ui.host.height==h &&
                    frontend.setupHost.viewWidth==w && frontend.setupHost.viewHeight==h &&
                    options.host.viewWidth==w && options.host.viewHeight==h,"Viewport after client resize");
        };
        auto drag=[&](int w,int h,bool belowMinimum=false) {
            auto startWidth=width,startHeight=height;
            SendMessageW(host.window,WM_ENTERSIZEMOVE,0,0);
            for (int delta:{-36,belowMinimum?-96:0}) {
                RECT box{0,0,w+delta,h+delta};
                Require(AdjustWindowRectEx(&box,DWORD(style),FALSE,
                        DWORD(GetWindowLongPtrW(host.window,GWL_EXSTYLE)))!=0,"Resize check frame");
                Require(SetWindowPos(host.window,nullptr,0,0,box.right-box.left,box.bottom-box.top,
                        SWP_NOMOVE|SWP_NOACTIVATE|SWP_NOZORDER)!=0,"Resize check client");
                Poll();
                Require(startWidth==width && startHeight==height,"No reset inside the sizing loop");
            }
            SendMessageW(host.window,WM_EXITSIZEMOVE,0,0);
            Poll();
            check(w,h);
            Require(ctx.prefs.ReadInt("Windows.Main.width",-1)==w &&
                    ctx.prefs.ReadInt("Windows.Main.height",-1)==h,"Persist windowed client size");
            Tick(1.f/60);
        };
        auto popup=[&](const char* button,const char* group,bool alreadyOpen=false) {
            if (!alreadyOpen) Click(setup.menu,button);
            auto* anchor=setup.menu->Find(button);
            auto* list=setup.menu->Find(group);
            Require(anchor && list && list->visible,"Visible resized dropdown");
            auto a=anchor->rect,r=list->rect;
            int center=a.x0+(a.x1-a.x0)/2;
            std::printf("Popup %s %ux%u anchor %d %d bounds %d %d %d %d\n",
                        group,width,height,center,a.y1,r.x0,r.y0,r.x1,r.y1);
            Require(r.x0==center-(r.x1-r.x0)/2 && r.y0==a.y1 &&
                    r.x0>=0 && r.x1<=int(width),"Popup anchored to its current row");
        };
        // At this width an old 1024-pixel clipping rectangle would displace
        // the faction list and the button hit areas to its left.
        drag(1216,816);
        drag(1024,768,true);
        drag(2400,1080);
        Click(menu.menu,"rb_skirmish");
        Click(menu.menu,"rb_creategame");
        Require(setup.active && !menu.active,"Lobby after title resize");
        popup("p1_faction_bg_p","g_faction_dropdown");
        Draw(".wide.png");
        Click(setup.menu,"b_faction_dropdown_2");
        GSMPlayerData player;
        Require(setup.ReadPlayer(0,player) && player.mUnknown29==1 && !player.mUnknown34,
                "Resized Cybran selection");
        popup("p1_faction_bg_p","g_faction_dropdown");
        drag(1251,815);
        popup("p1_faction_bg_p","g_faction_dropdown",true);
        ClickBackdrop();
        popup("p1_team_bg_p","g_team_dropdown");
        ClickBackdrop();
        popup("p1_color_bg_p","g_color_dropdown");
        ClickBackdrop();
        popup("p2_empty_bg","g_name_dropdown");
        ClickBackdrop();
        drag(2400,1080);
        popup("p1_faction_bg_p","g_faction_dropdown");
        Click(setup.menu,"b_faction_dropdown_3");
        Require(setup.ReadPlayer(0,player) && player.mUnknown29==2 && !player.mUnknown34,
                "Resized Illuminate selection");
        drag(1024,768);
        popup("p1_faction_bg_p","g_faction_dropdown");
        Draw(".small.png");
        Click(setup.menu,"b_faction_dropdown_1");
        Require(setup.ReadPlayer(0,player) && !player.mUnknown29 && !player.mUnknown34,
                "Resized UEF selection");
        std::puts("Windowed resize and skirmish popups passed");
    }
    void CheckLobbyEscape() {
        auto escape=[&] {
            host.Post(WM_KEYDOWN,VK_ESCAPE);
            host.Post(WM_KEYUP,VK_ESCAPE);
            Poll();
            Tick(1.f/60);
        };
        auto dismiss=[&](const char* control,const char* group) {
            auto* popup=setup.menu->Find(group);
            Require(popup && !popup->visible,"Lobby dropdown starts closed");
            Click(setup.menu,control);
            Require(popup->visible && setup.HasOpenDropdown(),"Click opens lobby dropdown");
            host.Post(WM_KEYDOWN,VK_ESCAPE,1<<30);
            Poll();
            Require(popup->visible && setup.active,"Ignore repeated Escape while a list is open");
            escape();
            Require(popup->visible && setup.active,"Escape leaves the lobby list open");
            ClickBackdrop();
            Require(!popup->visible && !setup.HasOpenDropdown() && setup.active && !menu.active,
                    "A backdrop click closes the list without leaving setup");
        };
        dismiss("p2_empty_bg","g_name_dropdown");
        dismiss("p1_faction_bg_p","g_faction_dropdown");
        dismiss("p1_team_bg_p","g_team_dropdown");
        dismiss("p1_color_bg_p","g_color_dropdown");
        dismiss("opt1_btn","lb_option");
        Click(setup.menu,"p2_empty_bg");
        // Name reservations survive leaving the lobby. Draw a different
        // name in this rehearsal so the subsequent match can still use
        // its fixed name draw without falling back after 100 duplicates.
        auto draw=frontend.setupHost.random;
        frontend.setupHost.random=[](int) { return 0; };
        Pick(setup.playerList,2);
        frontend.setupHost.random=std::move(draw);
        auto* session=frontend.front.sessions->Current();
        Require(session && session->PlayerCount()==2 &&
                !setup.menu->Find("g_name_dropdown")->visible,"Selecting an AI dismisses its list");
        escape();
        Require(setup.active && !menu.active && !dialog.IsOpen(),"Escape keeps lobby after AI selection");
        Click(setup.menu,"btn_back");
        Require(!setup.active && menu.active && !dialog.IsOpen(),"Back leaves the lobby after AI selection");
        std::puts("Lobby retained on Escape, backdrop and Back buttons passed");
    }
    void CheckCustomAI() {
        Click(setup.menu,"p2_empty_bg");
        Pick(setup.playerList,5);
        auto& editor=frontend.customAI;
        Require(editor.open && editor.scene && editor.rows.size()==7,"Open Custom AI");
        auto& level=*editor.rows.at(0);
        auto& speed=*editor.rows.at(2);
        Require(level.button && speed.bar && speed.right,"Custom AI controls");
        Click(editor.scene,level.button->name.c_str());
        Require(editor.dropdown->visible && editor.list.Count()==4,"Custom AI difficulties");
        Pick(editor.list,2);
        Require(speed.value->style.text=="50%" && !level.button->checked,"Hard build bonus and arrow");
        auto& bar=*speed.bar;
        int x=(bar.rect.x0+bar.rect.x1)/2,y=(bar.rect.y0+bar.rect.y1)/2;
        host.Post(WM_MOUSEMOVE,0,MAKELPARAM(x,y));
        host.Post(WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y));
        host.Post(WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(bar.rect.x1-2,y));
        Poll();
        Require(ctx.ui.host.capture==&bar && bar.style.fill>.9f,"Drag AI build bonus");
        host.Post(WM_LBUTTONUP,0,MAKELPARAM(bar.rect.x1-2,y));
        Poll();
        Require(!ctx.ui.host.capture,"Release AI build bonus");
        Click(editor.scene,speed.left->name.c_str());
        Draw(".custom_ai.png");
        host.Post(WM_KEYDOWN,VK_ESCAPE);
        host.Post(WM_KEYUP,VK_ESCAPE);
        Poll();
        Tick(1.f/60);
        Require(editor.open && editor.scene->visible,"Custom AI remains open on Escape");
        Click(editor.scene,"b_cancel");
        GSMPlayerData player;
        Require(!editor.open && !editor.scene->visible && setup.active && !setup.ReadPlayer(1,player),
                "Cancel discards Custom AI");
        Click(setup.menu,"p2_empty_bg");
        Pick(setup.playerList,5);
        auto* cancel=editor.scene->Find("b_cancel");
        Require(editor.open && cancel && !cancel->buttonPressed && !cancel->buttonState,
                "Reopened Custom AI clears the prior button highlight");
        editor.scene->Arrange(width,height);
        auto* row=editor.rows.at(2)->back;
        Require(row && row->rect.x0==int(width)/2-editor.width/2,"Center AI slider after resize");
        Click(editor.scene,"b_cancel");
        Require(!editor.open && !setup.ReadPlayer(1,player),"Repeated cancel leaves slot empty");
        std::puts("Skirmish Custom AI drag and cancel passed");
    }
    void CheckExclusions() {
        Click(setup.menu,"btn_exclusions");
        auto& panel=frontend.exclusions;
        Require(panel.active && panel.menu && panel.count==14,"Stock exclusions popup");
        Click(panel.menu,"exc_2");
        auto* check=panel.menu->Find("exc_2_check");
        Require(check && check->visible && panel.game.mOptions.count("AIR"),"No Air popup mark");
        Draw(".exclusions.png");
        auto* launch=setup.menu->Find("btn_launch");
        Require(launch,"Launch control");
        auto outside=MAKELPARAM((launch->rect.x0+launch->rect.x1)/2,(launch->rect.y0+launch->rect.y1)/2);
        host.Post(WM_MOUSEMOVE,0,outside);
        Poll();
        Require(Hit()!=launch,"Exclusions block underlying lobby controls");
        host.Post(WM_KEYDOWN,VK_ESCAPE);
        host.Post(WM_KEYUP,VK_ESCAPE);
        Poll();
        Tick(1.f/60);
        Require(panel.active && panel.menu->visible && check->visible,"Escape retains exclusions");
        Click(panel.menu,"b_2_2");
        Require(!panel.active && !panel.menu->visible && setup.active && !menu.active,
                "Cancel dismisses only the exclusions popup");
        Click(setup.menu,"btn_exclusions");
        Require(panel.active && !check->visible && panel.game.mOptions.empty(),"Cancel discarded No Air");
        Click(panel.menu,"b_2_2");
        Require(!panel.active && setup.active,"Cancel returns to the same lobby");
        std::puts("Skirmish exclusions Escape and Cancel passed");
    }
    void Exercise(int faction) {
        Require(menu.active && !setup.active,"Main menu at startup");
        Tick(1.f/60);
        Draw(".main.png");
        Require(background.draws==1,"Title movie draw");
        CheckExtras();
        host.Post(WM_KEYDOWN,VK_ESCAPE);
        Poll();
        Require(!dialog.IsOpen() && menu.active,"Escape leaves the main menu active");
        Click(menu.menu,"rb_quit");
        Require(dialog.IsOpen(),"Exit confirmation");
        host.Post(WM_KEYDOWN,VK_ESCAPE);
        Poll();
        Require(dialog.IsOpen(),"Escape leaves the quit prompt open");
        Draw(".exit.png");
        Click(dialog.Current(),"b_2_2");
        Require(!dialog.IsOpen() && !host.quit,"Cancel exit");
        auto enter=[&] {
            Click(menu.menu,"rb_skirmish");
            Draw(".create.png");
            Click(menu.menu,"rb_creategame");
            Require(!menu.active && setup.active && setup.loaded,"Open skirmish scene");
            Draw(".setup.png");
        };
        enter();
        CheckLobbyEscape();
        enter();
        Require(setup.mapList.Count()==int(ctx.maps.Maps().size()),"Skirmish map count");
        ScrollMaps();
        Pick(setup.mapList,1);
        Require(setup.map==&ctx.maps.Maps()[1],"Skirmish map selection");
        auto selected=setup.map->id;
        Draw(".map.png");
        CheckExclusions();
        CheckCustomAI();
        Click(setup.menu,"btn_back");
        Require(!setup.active && menu.active,"Leave skirmish setup");
        enter();
        Require(setup.map && setup.map->id==selected,"Retain map choice");
        ExerciseLaunch(faction);
    }
    // Use the ordinary title controls and installed catalog. Nothing in
    // this exercise can turn on a pack the running player did not find.
    void ExercisePack(int faction,const PackCheck& check) {
        Require(menu.active && !setup.active,"DLC title");
        Tick(1.f/60);
        auto* toggle=menu.menu->Find("g_DLC");
        auto* mark=menu.menu->Find("DLC_check");
        Require(toggle && mark && toggle->visible==check.present,"DLC switch availability");
        Draw(".main.png");
        if (check.present) {
            // Off starts as a cold profile. Exercise the transition from
            // the active pack on a previously visited lobby as well.
            if (!frontend.front.dlcEnabled) Click(menu.menu,"b_DLC");
            Require(mark->visible && session.SkirmishDLC(),"Enable DLC at title");
            Draw(".dlc.png");
            if (!check.enabled) {
                Click(menu.menu,"rb_skirmish");
                Click(menu.menu,"rb_creategame");
                Require(setup.active && ctx.maps.Maps().size()==36,"Enabled map count");
                Click(setup.menu,"btn_back");
                Click(menu.menu,"b_DLC");
                Require(!mark->visible && !session.SkirmishDLC(),"Disable DLC at title");
                Draw(".base.png");
            }
        }
        Click(menu.menu,"rb_skirmish");
        Click(menu.menu,"rb_creategame");
        auto& list=setup.mapList;
        const auto& maps=ctx.maps.Maps();
        auto* selected=ctx.maps.FindMap(check.map);
        Require(setup.active && setup.loaded && selected && list.Count()==int(maps.size()) &&
                maps.size()==(check.enabled?36u:26u),"DLC skirmish catalog");
        Require(painter.PrepareList(list) && list.Visible(),"DLC map list");
        const int row=int(selected-&maps.front());
        auto* bar=setup.menu->Find("mapsel_scrollbar");
        Require(bar && row>=0 && row<list.Count(),"DLC map row");
        auto r=bar->rect;
        host.Post(WM_MOUSEMOVE,0,MAKELPARAM((r.x0+r.x1)/2,(r.y0+r.y1)/2));
        for (int step=0;step<list.Count();++step) {
            int i=row-int(list.first);
            if (i>=0 && unsigned(i)<list.Visible()) break;
            PostWheel((r.x0+r.x1)/2,(r.y0+r.y1)/2,i<0?WHEEL_DELTA:-WHEEL_DELTA);
            Poll();
        }
        Pick(list,row);
        Require(setup.map==selected,"DLC lobby map selection");
        Draw(".map.png");
        std::printf("DLC lobby installed %d enabled %d maps %zu selected %s\n",
                    int(check.present),int(check.enabled),maps.size(),selected->id.c_str());
        ExerciseLaunch(faction);
    }
    void ExerciseLaunch(int faction) {
        Click(setup.menu,"p1_faction_bg_p");
        auto button="b_faction_dropdown_"+std::to_string(faction);
        Click(setup.menu,button.c_str());
        GSMPlayerData local;
        Require(setup.ReadPlayer(0,local) && local.mUnknown29==faction-1 && !local.mUnknown34,
                "Faction dropdown selection");
        Click(setup.menu,"p2_empty_bg");
        Draw(".players.png");
        Pick(setup.playerList,2);
        auto* manager=frontend.front.sessions->Current();
        Require(manager && manager->PlayerCount()==2,"AI seat");
        Draw(".ready.png");
        Click(setup.menu,"btn_launch");
        auto* game=dynamic_cast<SCGameSessionManager*>(manager);
        Require(game && game->Launching() && game->Countdown()>3,"Launch countdown");
        auto* modal=dialog.Current();
        auto* text=modal?modal->Find("t_dialog"):nullptr;
        auto* buttons=modal?modal->Find("g_buttons"):nullptr;
        Require(dialog.IsOpen() && modal && modal->visible && text && text->visible &&
                text->style.text==LOC(ctx.L,"<LOC order_0014>Launching") &&
                buttons && !buttons->visible && Hit()!=setup.menu->Find("btn_launch"),
                "Skirmish launch dialog");
        Draw(".countdown.png");
        for (int step=0;step<240 && !ctx.launches.Pending();++step) Tick(1.f/60);
        auto* pending=ctx.launches.Pending();
        Require(pending && pending->mManager.get()==game && pending->mInfo &&
                pending->mInfo->AsNew() && pending->mInfo->mArmies.size()==2 &&
                pending->mInfo->AsNew()->mRandomSeed==1234,"Skirmish menu launch");
        Require(!host.quit && !IsWindowVisible(host.window),"Hidden frontend exercise");
        library.Verify();
    }
    void Interactive() {
        using Clock=std::chrono::steady_clock;
        host.SetDiagnosticTitle(L"Supreme Commander 2  |  x64  |  Skirmish preview");
        // UIUtil.CreateCursor uses the default PC skin before a world exists.
        auto mouse=session.textures.device.LoadCachedTexture(
            "/textures/ui/common/game/cursors/selectable.dds",nullptr,false);
        host.nativeCursor=true;
        ShowWindow(host.window,SW_SHOW);
        auto last=Clock::now();
        while (!host.quit && !Ready()) {
            Poll();
            if (host.quit) break;
            if (host.minimized) {
                WaitMessage();
                last=Clock::now();
                continue;
            }
            auto now=Clock::now();
            Tick(std::min(.25f,std::chrono::duration<float>(now-last).count()));
            last=now;
            if (Ready()) break;
            host.DevicePointer(mouse,2,2);
            Draw();
            MsgWaitForMultipleObjects(0,nullptr,FALSE,16,QS_ALLINPUT);
        }
        host.ResetPointer();
        host.nativeCursor=false;
        if (!host.quit) {
            host.SetDiagnosticTitle(L"Supreme Commander 2  |  Loading skirmish...");
        }
    }
    void ContinueCampaign(Launch& launch,bool& ai,const std::string& next,int difficulty,bool skip,bool test) {
        if (test) {
            frontend.sessionHost.random=[] { return 123u; };
            frontend.sessionHost.ticks=[] { return std::int64_t(20); };
            frontend.services.elapsedTicks=[] { return 1234u; };
        }
        // BindMenus already wired the campaign session and launch queue.
        // Next Mission goes directly to loading. Initializing all title
        // scenes here also starts the main menu music and background movie.
        campaignHost.game.elapsedTicks=frontend.services.elapsedTicks;
        CampaignSummaryHost actions;
        actions.mission=&campaignHost;
        CampaignSummary result(actions);
        result.difficulty=difficulty;
        result.noNis=skip;
        Require(result.LaunchNext(next) && ctx.launches.Pending(),"Next mission launch request");
        // The launch queue owns the manager from here.
        frontend.front.sessions->Close();
        if (test) Require(!menu.menu && !frontend.front.background,"Next mission entered the title UI");
        session.Prepare(launch,ai,test);
        Require(session.campaign==next,"Next operation name");
        launch.inspect=test;
    }
    bool Run(Launch& launch,bool& ai,bool test,const std::string& expected={},int faction=1,int campaignMode=0,
             bool replayTest=false,PackCheck pack={}) {
        Open(test);
        SkirmishResultsLaunch::LobbyDialog lobby(session.results.dialog,dialog);
        // Loading an existing archive does not select a new faction.
        // gamemain_pc.LoadDialog falls back to the default loading movie
        // when a clean profile has no LoadingFaction entry yet.
        const int previousFaction=test?ctx.prefs.ReadInt("profile.LoadingFaction",0):0;
        if (!session.startup.message.empty()) Unavailable(session.startup.message.c_str());
        if (replayTest && campaignMode>=0) ExerciseReplay(pack.enabled);
        else if (test && !expected.empty()) ExerciseLoad(expected,campaignMode!=0,campaignMode==3);
        else if (campaignMode<0) {
            Require(test && menu.active && !Ready() && !IsWindowVisible(host.window),"Campaign return to title");
            Tick(1.f/60);
            background.TestFrames(8);
            Draw(".returned.png");
            library.Verify();
            std::printf("%s returned to title\n",replayTest?"Replay":"Campaign");
        } else if (campaignMode==4) ExerciseTutorial();
        else if (campaignMode) ExerciseCampaign(campaignMode==1);
        else if (test && pack.map) ExercisePack(faction,pack);
        else if (test) Exercise(faction);
        else Interactive();
        campaignHost.preview=nullptr;
        preview.reset();
        background.Close(frontend);
        frontend.Shutdown();
        if (host.quit) return false;
        if (campaignMode<0) return true;
        if (load.replay) return true;
        if (load.file.empty()) session.Prepare(launch,ai,test);
        if (test) Require(ctx.prefs.ReadInt("profile.LoadingFaction",0)==
                          (load.file.empty()?faction:previousFaction),
                          "Loading faction persisted in the player profile");
        launch.inspect=test;
        return true;
    }
};
} // namespace stockplay
