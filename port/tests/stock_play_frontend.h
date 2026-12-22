#pragma once
#include "stock_frontend_native.h"
#include "stock_play_movie.h"
#include <filesystem>
#include "stock_play_lobby.h"
#include "stock_replay_session.h"
#include "../src/moho/UIDialog.h"
#include "../src/moho/UISceneScrollBar.h"
#include <chrono>

namespace stockplay {
// Keep the profile and the session's user Lua state alive until its client
// manager has been released, even after removing the menu scenes.
struct MenuLaunchState {
    MenuFiles files;
    MenuImages textures;
    stockfrontend::Context context;
    std::unique_ptr<SessionLaunch> pending;
    SessionRestartData restart;

    MenuLaunchState(const char* data,const char* effects):files(data,effects) {
        auto movies=std::filesystem::path(data).parent_path()/"movies";
        DISK_GetFileSystem()->AddSearchPath(movies.string().c_str(),"/movies",true);
    }
    void Prepare(Launch& launch,bool& ai) {
        pending=context.launches.Take();
        Require(pending && pending->mInfo && pending->mInfo->AsNew() && pending->mClients &&
                pending->mLocalIndex==0,"Menu did not supply a local game");
        auto& info=*pending->mInfo->AsNew();
        // The simulation tears down its filesystem on exit. On restart the
        // frontend's catalog still owns the exact maps available at launch.
        launch.Recover(stockreplay::detail::Describe(info,ai),context.maps);
        Require(bool(pending->mManager),"Missing game manager");
        GSMGameData game;
        pending->mManager->ReadGame(game);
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
    draw::UnitOverlay overlay{library};
    ui::ScenePainter painter;
    DialogHost prompts;
    UIDialog dialog{prompts};
    FrontendSkirmish frontend;
    MenuBackground background;
    MainMenu& menu=frontend.main;
    SkirmishMenu& setup=frontend.setup;
    ui::Element* hover=nullptr;
    ui::Element* pressed=nullptr;
    int x=-1,y=-1,button=0,wheel=0;
    const char* path;

    FrontendWindow(Window& w,MenuLaunchState& f,const char* output)
        : host(w),session(f),ctx(f.context),painter(f.textures.device),
          frontend(ctx.ui,ctx.exit,ctx.prefs,ctx.L,ctx.maps,ctx.launches),path(output) {
        ctx.ui.host.width=width;
        ctx.ui.host.height=height;
        ctx.ui.host.device=&f.textures.device;
        frontend.host.reverb=[](const char*) {};
        frontend.host.play=[](const char*,SoundHandle&) {};
        BindDialog();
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
        Require(frontend.Initialize(),"Opening the stock frontend");
        if (!background.Open(frontend,session.textures.device,ctx.command)) {
            if (test) throw std::runtime_error("Title movie unavailable");
            std::fprintf(stderr,"Could not play FMV_FRONTEND.win.usm\n");
        }
        for (auto* scene:ctx.display.scenes) for (auto* e:scene->Layers()) {
            if (e->style.localize) {
                auto& text=e->style.text;
                text=LOC(ctx.L,text.c_str());
                if (text.compare(0,5,"<LOC ")==0 && text.find('>')!=std::string::npos)
                    text.erase(0,text.find('>')+1);
            }
            if (!painter.Prepare(*e)) throw std::runtime_error(e->name+" "+painter.Error());
        }
        std::printf("Frontend scenes %zu main %zu skirmish %zu\n",ctx.display.scenes.size(),
                    menu.menu->Layers().size(),setup.menu->Layers().size());
    }
    ui::Element* Hit() const {
        if (auto* captured=ctx.ui.host.capture) return captured;
        if (x<0 || y<0) return nullptr;
        if (dialog.IsOpen()) {
            auto* modal=dialog.Current();
            return modal?modal->Pick(x,y,false):nullptr;
        }
        return ui::PickSceneControl(ctx.display.scenes,x,y,false);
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
    }
    void Motion() {
        if (hover!=Hit()) {
            Send(hover,MET_MouseExit);
            hover=Hit();
            Send(hover,MET_MouseEnter);
        }
        Send(hover,MET_MouseMotion);
    }
    void Escape() {
        if (dialog.IsOpen()) dialog.SetVisible(false);
        else if (setup.active) {
            if (setup.dropdownSource) setup.CloseDropdowns();
            else if (auto* back=setup.menu->Find("btn_back")) {
                Send(back,MET_ButtonPress,1);
                Send(back,MET_ButtonRelease,1);
            }
        } else if (menu.active) {
            MauiEvent event;
            menu.Dispatch(MainMenuAction::Exit,event,nullptr,{});
        }
    }
    void Input(Window::Input e) {
        auto location=[&] { x=short(LOWORD(e.point));y=short(HIWORD(e.point));Motion(); };
        switch (e.type) {
        case WM_MOUSEMOVE:location();break;
        case WM_CANCELMODE:case WM_KILLFOCUS:case WM_CAPTURECHANGED:
            if (auto* captured=ctx.ui.host.capture) Send(captured,MET_ButtonRelease,button);
            if (pressed) Send(pressed,MET_MouseExit);
            if (hover==pressed) hover=nullptr;
            pressed=nullptr;
            button=0;
            break;
        case WM_MOUSELEAVE:
            if (!ctx.ui.host.capture) { x=y=-1;Motion(); }
            break;
        case WM_MOUSEWHEEL:
            wheel+=short(HIWORD(e.key));
            while (std::abs(wheel)>=WHEEL_DELTA) {
                int delta=wheel>0?WHEEL_DELTA:-WHEEL_DELTA;
                wheel-=delta;
                Send(Hit(),MET_WheelRotation,0,delta);
            }
            break;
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
            if (e.key==VK_ESCAPE && !(e.point&(1<<30))) Escape();
            else if (auto* hit=Hit();hit && frontend.List(*hit)) {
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
            if (host.quit || ctx.launches.Pending()) break;
            Input(event);
        }
        host.events.clear();
    }
    void Tick(float elapsed) {
        frontend.Update(elapsed);
        dialog.Update(elapsed);
        background.Update();
        Require(lua_gettop(ctx.L)==0,"Frontend Lua stack");
    }
    void Draw(const char* suffix=nullptr) {
        auto& r=host.renderer;
        r.SetViewport({0,0,width,height,0,1});
        r.Clear(true,false,false,0xff08101c,1,0);
        r.BeginScene();
        ui::ScenePainter::State state{width,height,hover,pressed,{},{}};
        state.list=[this](const ui::Element& e) { return frontend.List(e); };
        state.surface=[this](const ui::Element& e) { return background.Draw(overlay.Primitives(),e); };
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
        Require(e && e->visible && e->enabled,"Menu item is unavailable");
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
        host.Post(WM_MOUSEWHEEL,MAKEWPARAM(0,-WHEEL_DELTA));
        Poll();
        Require(list.first==1,"Menu wheel down");
        host.Post(WM_MOUSEWHEEL,MAKEWPARAM(0,WHEEL_DELTA));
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
        ClickAt(*target,cx,r.y1-4);
        Require(list.first==visible,"Menu page down");
        ClickAt(*target,cx,r.y0+2);
        Require(!list.first,"Menu page up");
        std::printf("Menu wheel, drag and page passed %u of %u visible\n",visible,count);
    }
    void Exercise() {
        Require(menu.active && !setup.active,"Main menu at startup");
        Tick(1.f/60);
        Draw(".main.png");
        Require(background.draws==1,"Title movie draw");
        host.Post(WM_KEYDOWN,VK_ESCAPE);
        Poll();
        Require(dialog.IsOpen(),"Exit confirmation");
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
        Require(setup.mapList.Count()==int(ctx.maps.Maps().size()),"Skirmish map count");
        ScrollMaps();
        Pick(setup.mapList,1);
        Require(setup.map==&ctx.maps.Maps()[1],"Skirmish map selection");
        auto selected=setup.map->id;
        Draw(".map.png");
        Click(setup.menu,"btn_back");
        Require(!setup.active && menu.active,"Leave skirmish setup");
        enter();
        Require(setup.map && setup.map->id==selected,"Retain map choice");
        Click(setup.menu,"p2_empty_bg");
        Draw(".players.png");
        Pick(setup.playerList,2);
        auto* manager=frontend.front.sessions->Current();
        Require(manager && manager->PlayerCount()==2,"AI seat");
        Draw(".ready.png");
        Click(setup.menu,"btn_launch");
        auto* game=dynamic_cast<SCGameSessionManager*>(manager);
        Require(game && game->Launching() && game->Countdown()>3,"Launch countdown");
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
        SetWindowTextW(host.window,L"Supreme Commander 2  |  x64  |  Skirmish preview");
        host.nativeCursor=true;
        ShowWindow(host.window,SW_SHOWNORMAL);
        auto last=Clock::now();
        while (!host.quit && !ctx.launches.Pending()) {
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
            if (ctx.launches.Pending()) break;
            Draw();
            MsgWaitForMultipleObjects(0,nullptr,FALSE,16,QS_ALLINPUT);
        }
        host.nativeCursor=false;
        if (!host.quit) {
            SetWindowTextW(host.window,L"Supreme Commander 2  |  Loading skirmish...");
            ShowWindow(host.window,SW_HIDE);
        }
    }
    bool Run(Launch& launch,bool& ai,bool test) {
        Open(test);
        if (test) Exercise();
        else Interactive();
        background.Close(frontend);
        frontend.Shutdown();
        if (host.quit) return false;
        session.Prepare(launch,ai);
        launch.inspect=test;
        return true;
    }
};
} // namespace stockplay
