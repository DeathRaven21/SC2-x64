#pragma once
#include "stock_frontend_native.h"
#include "stock_play_lobby.h"
#include "stock_play_movie.h"
#include "../src/moho/LoadingScreen.h"
#include "../src/moho/LoadingScreenLua.h"
#include "../src/moho/MoviePlayback.h"

namespace stockplay {
inline void PrepareLayers(ui::Scene& scene,ui::ScenePainter& painter,lua_State* L) {
    if (!painter.PrepareLayers(scene,L)) throw std::runtime_error(painter.Error());
}

// The Lua closures borrow a screen for the life of this menu session. A
// restart reuses the same preference table and resets the transition flag.
struct LoadingDialog {
    stockfrontend::Context& ctx;
    LoadingScreenHost host{ctx.ui,ctx.exit,ctx.L};
    LoadingScreen screen{host};
    LuaInitGroups groups;
    AudioScripts sounds{groups};
    LoadingScreenLuaBindings bindings{groups,screen};
    MoviePlaybackHost movieHost{ctx.ui};
    MoviePlayback playback{movieHost};
    MoviePlaybackLuaBindings movies{groups,playback};
    explicit LoadingDialog(stockfrontend::Context& c):ctx(c) {
        if (!PlayerAudio::Enabled()) host.play=[](const char*,SoundHandle&) {};
        auto apply=[this] {
            groups.core.Apply(ctx.L);
            groups.user.Apply(ctx.L);
        };
        // SoundHandle is the first reflected type on the title VM.
        stockskirmish::BindReflected(ctx.L,apply);
        sounds.Install(ctx.L,true,false);
        if (PlayerAudio::Enabled()) ctx.ui.builtins.play={};
    }
};

struct MatchLoading {
    using Clock=std::chrono::steady_clock;
    Window& host;
    stockfrontend::Context& ctx;
    LoadingScreen& screen;
    CD3DDeviceResources& device;
    Library library;
    draw::UnitOverlay overlay{library};
    ViewResources viewResources{overlay,device};
    ui::ScenePainter painter;
    WindowMovie video;
    std::unique_ptr<ui::SceneMovie> movie;
    Clock::time_point last{};
    bool test=false;
    unsigned paints=0,draws=0;
    std::string capture;

    MatchLoading(Window& w,LoadingDialog& ui,MenuImages& images)
        :host(w),ctx(ui.ctx),screen(ui.screen),device(images.device),painter(device) {
        viewResources.restoreScene=[this] { ctx.ui.Resize(width,height); };
    }
    MatchLoading(const MatchLoading&)=delete;
    MatchLoading& operator=(const MatchLoading&)=delete;
    ~MatchLoading() {
        ctx.ui.movie={};
        movie.reset();
        if (screen.panel) screen.Shutdown();
    }
    void Draw(const std::string& capture={}) {
        if (capture.empty()) return DrawFrame(capture);
        auto previous=draws;
        try { DrawFrame(capture); }
        catch (const terrainframe::CaptureInterrupted&) {
            draws=previous;
            DrawFrame(capture);
        }
    }
    void DrawFrame(const std::string& capture) {
        if (!capture.empty() && host.renderer.Test()!=gal::DeviceStatus::Ready) {
            host.Poll();
            if (test && movie && movie->playing) video.Advance(*movie,1);
        }
        auto& r=host.renderer;
        r.SetViewport({0,0,width,height,0,1});
        r.Clear(true,false,false,0xff000000,1,0);
        r.BeginScene();
        ui::ScenePainter::State state{int(width),int(height),nullptr,nullptr,{},{}};
        state.surface=[this](const ui::Element& e) {
            if (movie && &e==&movie->node && movie->playing) {
                movie->Draw(overlay.Primitives());
                ++draws;
            }
            return true;
        };
        bool ok=painter.Draw(overlay.Primitives(),*screen.panel,state);
        r.EndScene();
        r.GetPipelineState()->ClearTextures();
        if (!ok) throw std::runtime_error(painter.Error());
        if (!capture.empty()) Readback(r,r.GetHeadOutput(0).colors[0],capture.c_str());
        r.Present(0);
        ++paints;
    }
    void Open(bool hidden,const char* output) {
        test=hidden;
        if (test && output) capture=output;
        if (test) Require(!IsWindowVisible(host.window),"Loading test window visible");
        if (!painter.Initialize(ctx.L)) throw std::runtime_error(painter.Error());
        video.Start(device,ctx.command,test);
        ctx.ui.movie=[this](ui::Element& e) -> ui::SceneMovie* {
            if (!movie && e.name=="movie_bg")
                movie=std::make_unique<ui::SceneMovie>(e,&video.player);
            return movie && &e==&movie->node?movie.get():nullptr;
        };
        // gamemain_pc.LoadDialog looks in the enclosing profile, then
        // uses the installed faction table. MovieSystem resolves .sfd to .usm.
        ctx.Script(R"lua(
local profile=GetPreference('profile',{})
local entry=import('/lua/common/factions.lua').Factions[profile.LoadingFaction]
UIShowLoadingScreen(entry and entry.loadingMovie or '/movies/cybran_load.sfd')
assert(not UIGetTransitionToGame())
)lua");
        Require(screen.panel && screen.Visible() && ctx.ui.disabled,"PC loading scene");
        PrepareLayers(*screen.panel,painter,ctx.L);
        ctx.ui.ticks.Update(0,&ctx.ui.stack);
        auto* tip=screen.panel->Find("label_tip");
        bool valid=movie && movie->player && movie->playing && movie->player->IsLoaded();
        if (valid) {
            auto& stream=*movie->player;
            std::printf("Loading movie %s %dx%d %d frames %.3f fps\n",movie->path.c_str(),
                        stream.Width(),stream.Height(),stream.GetNumFrames(),double(stream.GetFrameRate()));
        } else std::fprintf(stderr,"Missing loading movie\n");
        std::printf("Loading tip %.1fs %s\n",double(screen.interval),tip?tip->style.text.c_str():"");
        Draw(test && output?std::string(output)+".loading.png":"");
        if (test) {
            Require(valid && draws==1 && movie->player->Plane(0) && movie->player->Plane(1) &&
                    movie->player->Plane(2),"Loading movie draw");
            Require(tip && tip->visible && !tip->style.text.empty() &&
                    tip->style.text.find("<LOC ")==std::string::npos && screen.interval==15.f &&
                    screen.remaining==screen.interval,"Loading tip localization or refresh");
            video.Advance(*movie,15);
            PlayerAudio::Pump("loading",.25f);
            PlayerAudio::Pump("loading",.25f);
            ctx.ui.ticks.Update(.5f,&ctx.ui.stack);
            Draw(output?std::string(output)+".loading_motion.png":"");
            Require(draws==2 && screen.remaining==14.5f,"Loading animation and timer");
        }
        last=Clock::now();
    }
    void Update() {
        host.Poll();
        host.events.clear();  // The game disables input during StartLoadingDialog.
        Redraw();
    }
    void Redraw() {
        auto now=Clock::now();
        float elapsed=std::chrono::duration<float>(now-last).count();
        if (host.quit || host.minimized || elapsed<1.f/30) return;
        last=now;
        PlayerAudio::Pump("loading",elapsed);
        ctx.ui.ticks.Update(elapsed,&ctx.ui.stack);
        if (movie && movie->player) {
            if (test) video.Advance(*movie,1);
            else movie->Update();
        }
        Draw();
    }
    struct Closed {};
    void Wait(unsigned milliseconds) {
        Update();
        if (host.quit) throw Closed{};
        if (milliseconds) MsgWaitForMultipleObjects(0,nullptr,FALSE,milliseconds,QS_ALLINPUT);
    }
    void StartMission() {
        Update();
        ctx.Script("UILoadingAllowPlayerReady(false) UILoadingScreenPushToFront() "
                   "UILoadingScreenLoadComplete() assert(not UIGetTransitionToGame())");
        Require(screen.ready && !screen.enabled && !screen.completed,"Waiting for campaign permission");
        if (test) {
            for (auto name:{"movie_bg","top_bg","btm_bg"}) {
                auto* item=screen.panel->Find(name);
                Require(item!=nullptr,"Loading screen surface");
                const auto& r=item->rect;
                int x=(r.x0+r.x1)/2,y=(r.y0+r.y1)/2;
                Require(screen.panel->Pick(x,y,true)==item,"Loading screen hit test");
                PlayerReady(1,x,y);
                Require(!screen.completed,"Early press waits for campaign permission");
            }
        }
    }
    void PlayerReady(int button,int x,int y) {
        // The bars above and below the movie have their own press actions.
        // Loading intentionally blocks normal menu input, so route this
        // event to the control under the pointer on the loading scene.
        auto* item=screen.panel->Pick(x,y,true);
        if (!item) return;
        MauiEvent event;
        event.type=MET_ButtonPress;
        event.keyCode=button;
        event.x=float(x);
        event.y=float(y);
        ctx.ui.ticks.Dispatch(*item,event);
    }
    void ShowContinue() {
        Require(screen.ready && screen.enabled && !screen.completed,"Campaign permission");
        auto* group=screen.panel->Find("g_load_complete");
        Require(group && group->visible,"Campaign prompt");
        Draw(capture.empty()?"":capture+".continue.png");
        if (test) {
            host.Post(WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(width/2,height/2));
            host.Post(WM_LBUTTONUP,0,MAKELPARAM(width/2,height/2));
        }
    }
    bool ContinueMission(bool wait) {
        while (!screen.completed) {
            host.Poll();
            if (host.quit) throw Closed{};
            for (auto& event:host.events) {
                // Each of the three loading-screen surfaces binds PlayerReady
                // to the mouse press. Keys leave the ready prompt in place.
                int button=event.type==WM_LBUTTONDOWN?1:event.type==WM_RBUTTONDOWN?2:
                           event.type==WM_MBUTTONDOWN?3:0;
                if (button) {
                    PlayerReady(button,short(LOWORD(event.point)),short(HIWORD(event.point)));
                    if (screen.completed) break;
                }
            }
            host.events.clear();
            if (test) Require(screen.completed,"Click to start the campaign");
            if (!screen.completed) {
                Redraw();
                if (!wait) return false;
                MsgWaitForMultipleObjects(0,nullptr,FALSE,16,QS_ALLINPUT);
            }
        }
        ctx.Script("assert(UIGetTransitionToGame())");
        Complete();
        return true;
    }
    void Finish() {
        Update();
        ctx.Script("UILoadingScreenPushToFront() UILoadingScreenLoadComplete() assert(UIGetTransitionToGame())");
        Complete();
    }
    void Complete() {
        Require(screen.completed && screen.pending && !screen.Visible() && !ctx.ui.disabled,
                "Loading transition");
        ctx.ui.movie={};
        movie.reset();
        ctx.ui.ticks.Update(0,&ctx.ui.stack);
        Require(!screen.panel && !lua_gettop(ctx.L),"Loading scene teardown");
        host.events.clear();
        std::printf("Loading complete %u paints %u movie draws\n",paints,draws);
        if (test) library.Verify();
    }
};
} // namespace stockplay
