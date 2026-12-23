#pragma once
#include "stock_play_setup.h"
#include "stock_play_window.h"
#include "../src/moho/UISceneDraw.h"
#include "../src/moho/SkirmishLobby.h"
#include "../src/moho/SkirmishSetup.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/DoScript.h"
#include "../src/moho/UnitOverlay.h"
#include "gpg/PipelineState.h"
#include <numeric>

namespace stockplay {
struct MenuFiles {
    MenuFiles(const char* data,const char* effects) { Mount(data,effects); }
    void Mount(const char* data,const char* effects) {
        if (auto packages=StockGameData::Open()) {
            DISK_SetFileSystem(std::move(packages));
            return;
        }
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        auto* fs=DISK_GetFileSystem();
        for (auto* path:{"lua.old","loc_US.scd"}) fs->AddSearchPath(path,"/",false);
        for (auto* name:{"ui.scd","fonts.scd","maps.scd","textures.scd","z_diff1.scd"}) {
            std::string path=std::string(data)+"/"+name;
            fs->AddSearchPath(path.c_str(),"/",false);
        }
        fs->AddSearchPath(effects,"/",false);
    }
    ~MenuFiles() { DISK_SetFileSystem({}); }
};
struct MenuImages {
    ResourceManager manager;
    CD3DDeviceResources device;
    D3DResourceCalls Options() {
        D3DResourceCalls c;
        c.resources=&manager;
        c.read=DISK_CopyFile;
        return c;
    }
    MenuImages():device(Options()) { device.RegisterTextureFactories();manager.Initialize(); }
};

struct MenuController {
    using Lobby=ui::SkirmishLobby;
    using Result=Lobby::Result;
    Window& host;
    Lobby& lobby;
    int x=-1,y=-1,mouse=0,wheel=0;
    std::string pressed;
    Result state=Result::Waiting;

    MenuController(Window& window,Lobby& setup):host(window),lobby(setup) {}
    void Input(Window::Input e) {
        auto update=[&] { x=short(LOWORD(e.point));y=short(HIWORD(e.point)); };
        auto current=[&]() -> std::string {
            auto* widget=lobby.Pick(x,y);
            return widget?widget->name:"";
        };
        switch (e.type) {
        case WM_CANCELMODE: case WM_CAPTURECHANGED: case WM_KILLFOCUS:
            mouse=0;
            break;
        case WM_MOUSEMOVE: update();break;
        case WM_MOUSELEAVE: x=y=-1;break;
        case WM_MOUSEWHEEL:
            wheel+=short(HIWORD(e.key));
            if (auto rows=wheel/WHEEL_DELTA) {
                wheel-=rows*WHEEL_DELTA;
                lobby.Scroll(-rows);
            }
            break;
        case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK:
            update();
            pressed=current();
            mouse=e.type==WM_LBUTTONDOWN || e.type==WM_LBUTTONDBLCLK?1:2;
            break;
        case WM_LBUTTONUP: case WM_RBUTTONUP:
            update();
            if (mouse==(e.type==WM_LBUTTONUP?1:2) && pressed==current())
                state=lobby.Click(x,y,mouse==2);
            mouse=0;
            break;
        case WM_KEYDOWN:
            if (e.key==VK_ESCAPE && !(e.point&(1<<30))) state=lobby.Back();
            if (e.key==VK_UP || e.key==VK_DOWN) lobby.Scroll(e.key==VK_UP?-1:1);
            if (e.key==VK_PRIOR || e.key==VK_NEXT) lobby.Scroll(e.key==VK_PRIOR?-6:6);
            if (e.key==VK_HOME || e.key==VK_END) lobby.Scroll(e.key==VK_HOME?-100:100);
            break;
        }
    }
    void Poll() {
        host.Poll();
        for (auto e:host.events) {
            if (state!=Result::Waiting || host.quit) break;
            Input(e);
        }
        host.events.clear();
        if (host.quit) state=Result::Back;
    }
    void Click(const std::string& id,bool right=false) {
        auto* e=lobby.Find(id);
        Require(e && e->visible,"Missing skirmish button "+id);
        auto r=e->rect;
        int px=(r.x0+r.x1)/2,py=(r.y0+r.y1)/2;
        Require(lobby.Pick(px,py)==e,"Unreachable lobby button "+id);
        auto point=MAKELPARAM(px,py);
        host.Post(WM_MOUSEMOVE,0,point);
        host.Post(right?WM_RBUTTONDOWN:WM_LBUTTONDOWN,right?MK_RBUTTON:MK_LBUTTON,point);
        host.Post(right?WM_RBUTTONUP:WM_LBUTTONUP,0,point);
        host.Post(WM_CAPTURECHANGED);
        Poll();
    }
};

// Freeze the choices before releasing the menu VM. Resolve random
// locations from a permutation, so no two seats get the same marker.
inline void Configure(Launch& next,const ui::SkirmishLobby& lobby,bool& ai,SharedRandom& random) {
    auto& match=next.match;
    auto& map=next.map;
    Require(lobby.Ready(),"Cannot launch this team setup");
    map=lobby.Map();
    match.id=map.id;
    match.settings=lobby.Options();
    match.sides.clear();
    std::vector<unsigned> positions(map.starts.size());
    std::iota(positions.begin(),positions.end(),0u);
    if (match.Option("TeamSpawn")=="random") {
        for (unsigned count=unsigned(positions.size());count>1;--count)
            std::swap(positions[count-1],positions[random.Next()%count]);
    }
    next.enemyStart=0;
    for (const auto& seat:lobby.Seats()) {
        if (!seat.occupied) continue;
        auto position=positions.at(seat.start);
        auto faction=seat.faction==4?int(1+random.Next()%3):seat.faction;
        if (match.sides.empty()) next.start=int(position+1);
        else if (match.sides.size()==1) next.enemyStart=int(position+1);
        match.sides.push_back({map.starts[position].army,faction,seat.team,seat.color,seat.ai});
    }
    ai=match.sides.size()>1 && !match.sides[1].personality.empty();
    match.Validate(ai);
}

inline bool Setup(Window& host,Launch& next,bool& ai,const char* data,const char* effects,
                  const char* path,bool exercise,const std::string& mode) {
    using Result=ui::SkirmishLobby::Result;
    MenuFiles files(data,effects);
    ScriptState vm;
    auto* L=vm.Get();
    RegisterDoScript(L);
    SkirmishSetup setup;
    setup.Load(L);
    MenuImages textures;
    Library library;
    draw::UnitOverlay overlay(library);
    ViewResources viewResources(overlay,textures.device);
    ui::ScenePainter painter(textures.device);
    ui::SkirmishLobby lobby(painter,setup);
    if (!painter.Initialize(L) || !lobby.Load(L,width,height,next.match.id,true))
        throw std::runtime_error(lobby.Error());
    MenuController input(host,lobby);
    auto draw=[&](const char* suffix=nullptr) {
        auto& r=host.renderer;
        r.SetViewport({0,0,width,height,0,1});
        r.Clear(true,false,false,0xff142038,1,0);
        r.BeginScene();
        bool ok=lobby.Draw(overlay.Primitives(),input.x,input.y,input.mouse==1);
        r.EndScene();
        r.GetPipelineState()->ClearTextures();
        if (!ok) throw std::runtime_error(lobby.Error());
        if (suffix && path)
            Readback(r,r.GetHeadOutput(0).colors[0],(std::string(path)+suffix).c_str());
        r.Present(0);
    };
    if (exercise) {
        Require(!IsWindowVisible(host.window),"Hidden setup window");
        draw(".lobby.png");
        input.Click("p1_color_bg_p");
        input.Click("b_color_dropdown_2");
        Require(lobby.Seats()[0].color==1 && lobby.Seats()[1].color==0,"Swap lobby colors");
        input.Click("p1_color_bg_p");
        input.Click("b_color_dropdown_1");
        input.Click("p2_name_bg");
        host.Post(WM_KEYDOWN,VK_ESCAPE);
        input.Poll();
        Require(input.state==Result::Waiting && !lobby.Find("ai_Normal"),"Dismiss setup menu");
        if (mode=="--test-lobby") {
            unsigned count=0;
            for (auto& entry:setup.Maps()) {
                if (!lobby.Find(entry.id)) {
                    host.Post(WM_KEYDOWN,VK_NEXT);
                    input.Poll();
                }
                input.Click(entry.id);
                Require(lobby.Map().id==entry.id,"Incorrect map row");
                for (unsigned i=1;i<=8;++i) {
                    auto* marker=lobby.Find("topdown"+std::to_string(i)+"_btn");
                    Require(marker && marker->visible==(i<=entry.starts.size()),"Incorrect flag count");
                }
                draw();
                ++count;
            }
            std::printf("Lobby previewed %u maps\n",count);
            host.Post(WM_KEYDOWN,VK_HOME);
            input.Poll();
        }
        input.Click("mapsel_scrollbar_down_end");
        input.Click("sc2_mp_306");
        Require(lobby.Map().id=="sc2_mp_306","Last skirmish map");
        host.Post(WM_MOUSEWHEEL,MAKEWPARAM(0,30*WHEEL_DELTA));
        input.Poll();
        input.Click("sc2_mp_001");
        input.Click("p2_name_bg");
        input.Click("ai_Remove");
        Require(!lobby.Ready() && !lobby.Find("btn_launch")->enabled,"Require an opponent");
        if (mode=="--test-solo") {
            input.Click("opt1_btn");
            input.Click("option_sandbox");
            Require(lobby.Ready(),"Solo Infinite War");
        } else if (mode=="--test-team") {
            for (int i=2;i<=8;++i) {
                input.Click("p"+std::to_string(i)+"_empty_bg");
                input.Click(i==8?"ai_Cheat":"ai_Normal");
                input.Click("p"+std::to_string(i)+"_team_bg_p");
                input.Click(i<=4?"b_team_dropdown_opt1":"b_team_dropdown_opt2");
            }
            input.Click("p1_faction_bg_p");
            input.Click("b_faction_dropdown_4");
            input.Click("opt2_btn");
            input.Click("option_random");
            input.Click("opt5_btn");
            input.Click("option_none");
            input.Click("opt6_btn");
            input.Click("option_fast");
        } else {
            input.Click("sc2_mp_002");
            input.Click("p1_faction_bg_p");
            draw(".factions.png");
            input.Click("b_faction_dropdown_3");
            input.Click("p2_empty_bg");
            draw(".ai.png");
            input.Click("ai_Hard");
            input.Click("p2_color_bg_p");
            input.Click("b_color_dropdown_8");
            input.Click("p3_empty_bg");
            input.Click("ai_Easy");
            input.Click("p3_team_bg_p");
            input.Click("b_team_dropdown_opt2");
            input.Click("opt1_btn");
            draw(".options.png");
            input.Click("option_domination");
            input.Click("opt4_btn");
            input.Click("option_5");
            input.Click("opt6_btn");
            input.Click("option_adjustable");
            input.Click("topdown4_btn");
            input.Click("topdown6_btn",true);
            auto& seats=lobby.Seats();
            Require(seats[0].start==3 && seats[1].start==5 && seats[2].start==2,"Seat assignment");
            Require(seats[0].faction==3 && seats[1].color==7 && seats[2].team==2,"Lobby choices");
            Require(seats[1].ai=="Hard" && seats[2].ai=="Easy","Lobby AI");
        }
        draw(".ready.png");
        input.Click("btn_launch");
        Require(input.state==Result::Launch,"Launch skirmish");
        library.Verify();
    } else {
        SetWindowTextW(host.window,L"Supreme Commander 2  |  x64  |  Skirmish");
        ShowWindow(host.window,SW_SHOWNORMAL);
        while (input.state==Result::Waiting) {
            input.Poll();
            if (input.state!=Result::Waiting) break;
            if (!host.minimized) draw();
            MsgWaitForMultipleObjects(0,nullptr,FALSE,host.minimized?INFINITE:16,QS_ALLINPUT);
        }
    }
    if (input.state!=Result::Launch) return false;
    if (exercise) {
        SharedRandom random(1550000000,777);
        Configure(next,lobby,ai,random);
    } else Configure(next,lobby,ai,SharedRandom::Get());
    next.inspect=exercise;
    auto& m=next.match;
    std::printf("Lobby %s armies %zu victory %s spawn %s rush %s fog %s speed %s\n",
                m.id.c_str(),m.sides.size(),m.Option("Victory").c_str(),m.Option("TeamSpawn").c_str(),
                m.Option("NoRushOption").c_str(),m.Option("FogOfWar").c_str(),m.Option("GameSpeed").c_str());
    if (!exercise) {
        SetWindowTextW(host.window,L"Supreme Commander 2  |  Loading skirmish...");
        ShowWindow(host.window,SW_HIDE);
    }
    return true;
}
} // namespace stockplay
