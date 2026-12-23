#include "stock_frontend_native.h"
#include "FrontendOptions.h"
#include "GamePauseMenu.h"
#include "LocalOptionsView.h"
#include "stock_world_input.h"
#include "CameraList.h"
#include "WorldViewSettings.h"
#include "UISceneScrollBar.h"

namespace {
using namespace Moho;
using stockskirmish::Require;
struct Mount {
    Mount() {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto* name:{"lua.old","loc_US.scd","ui.scd","fonts.scd"})
            DISK_GetFileSystem()->AddSearchPath(name,"/",false);
    }
    ~Mount() { DISK_SetFileSystem({}); }
};
struct Match : stockfrontend::Context {
    ui::GamePauseHost game{ui};
    ui::GamePauseMenu pause{game};
    GameDisplayHost::Context current{GameDisplayHost::Context::D3D9};
    ui::ListBox::Font rows{18.f,0,{}};
    int transitions=0;
    bool paused=false,prior=false;
    explicit Match(CUserPrefs* shared,bool campaign) : stockfrontend::Context(shared) {
        ui.ticks.clock=[] { return 1.; };
        if (campaign) {
            ui.host.width=1600;
            ui.host.height=900;
        }
        current.AddHead({nullptr,nullptr,false,{unsigned(ui.host.width),unsigned(ui.host.height),0}});
        current.pixelProfile=9;
        game.hasSession=true;
        game.campaign=campaign;
        game.pause=[this] { prior=paused;paused=true;++transitions; };
        game.resume=[this] { paused=prior;++transitions; };
        Console::Get().Register(L);
        Script(R"lua(
function SessionIsActive() return true end
function DebugFacilitiesEnabled() return false end
function CurrentTime() return 23.25 end
function GetGameTimeSeconds() return 17.0 end
volume,played,tasks={},{},{}
function ForkThread(work) table.insert(tasks,work) end
function WaitSeconds(delay) assert(delay==.5) end
function PlayVoice(path) preview=path;return 'voice' end
function SetVolume(name,value)
    volume[name]=value
    volumeCalls=(volumeCalls or 0)+1
end
function PlaySound(path) table.insert(played,path) end
function UIOptionsSetValue() return 'previous' end
)lua");
        if (!campaign) Script(stockworld::ui);
        Script(R"lua(
oldSet=UIOptionsSetValue
oldPlay=PlaySound
oldVolume=SetVolume
oldClock=CurrentTime
oldConsole=ConExecute
oldSession=SessionIsActive
)lua");
        if (!shared) {
            EnsureUserProfile(L,"Player");
            Require(GetUserProfileName(L)=="Player","private player name");
        }
        Require(pause.Initialize(),"load PC ingame_menu");
    }
    ui::LocalOptionsView::Services Config(FrontendOptions* retained) {
        ui::LocalOptionsView::Services services;
        services.lua=L;
        services.preferences=&prefs;
        services.retained=retained;
        services.width=int(ui.host.width);
        services.height=int(ui.host.height);
        services.context=[this]() -> const GameDisplayHost::Context& { return current; };
        services.listFont=&rows;
        return services;
    }
    void Enter(ui::LocalOptionsView& view,bool alreadyPaused=false) {
        paused=alreadyPaused;
        int count=transitions;
        pause.Show(true);
        Require(paused && pause.Requested() && transitions==count+1,"pause show");
        auto* e=pause.Panel()->Find("b_options");
        Require(e && e->visible && e->enabled,"stock b_options visible and enabled");
        auto events=e->events.find(22);
        Require(events!=e->events.end() && !events->second.empty() &&
                events->second.front().name=="RequestOptions","stock PC event 22");
        int x=(e->rect.x0+e->rect.x1)/2,y=(e->rect.y0+e->rect.y1)/2;
        Require(ui::PickSceneControl(display.scenes,x,y,false)==e,"pick b_options");
        MauiEvent event;
        event.x=float(x);
        event.y=float(y);
        event.keyCode=2;
        for (int button:{2,1}) {
            event.keyCode=button;
            event.type=MET_ButtonPress;
            ui.ticks.Dispatch(*e,event);
            event.type=MET_ButtonRelease;
            ui.ticks.Dispatch(*e,event);
            if (button==2) Require(!view.Visible() && pause.Requested(),"ignore right click");
        }
        Require(!pause.Requested() && !pause.Panel()->visible && paused && view.Visible() &&
                transitions==count+3 && game.options && game.options->visible,"local pause ownership");
        pause.Toggle();
        Require(!pause.Requested() && paused && game.options->visible,"pause toggle blocked");
        Require(lua_gettop(L)==0,"balanced after RequestOptions");
        Script(R"lua(
assert(SessionIsActive()==true and oldSession==SessionIsActive)
assert(oldClock==CurrentTime and CurrentTime()==23.25 and GetGameTimeSeconds()==17)
assert(oldConsole==ConExecute and oldPlay==PlaySound and oldVolume==SetVolume)
assert(UIOptionsSetValue~=oldSet and type(UIShowKeyBindings)=='function')
)lua");
    }
    void ClickAt(ui::LocalOptionsView& view,ui::Element& item,int x,int y) {
        auto* hit=view.Pick(x,y);
        if (hit!=&item) throw std::runtime_error("Expected "+item.name+", found "+(hit?hit->name:"none"));
        view.Pointer(MET_MouseMotion,x,y);
        view.Pointer(MET_ButtonPress,x,y,1);
        view.Pointer(MET_ButtonRelease,x,y,1);
        Require(lua_gettop(L)==0,"balanced player VM");
    }
    void Click(ui::LocalOptionsView& view,const char* name) {
        auto* e=view.Find(name);
        if (!e || !e->visible || !e->enabled) throw std::runtime_error(std::string("Unavailable ")+name);
        ClickAt(view,*e,(e->rect.x0+e->rect.x1)/2,(e->rect.y0+e->rect.y1)/2);
    }
    void Check(FrontendOptions* retained,CameraList& cameras) {
        const auto name=GetUserProfileName(L);
        auto prefix="profile.profiles."+std::to_string(prefs.ReadInt("profile.current",-1))+".";
        auto key=prefix+"options.wheel_sensitivity";
        auto initial=prefs.ReadInt(key,40);
        auto startVolume=prefs.ReadInt(prefix+"options.master_volume",100);
        auto& zoom=cameras.Defaults().settings.zoomAmount;
        float before=zoom;
        auto* active=ui::SceneRuntime::Current();
        auto* command=Console::Get().Find("SC_PrimaryAdapter");
        Require(!prefs.HasFile(),"headless profile");
        {
            ui::LocalOptionsView view;
            Require(!view.Bind(game,{}) && !game.openOptions,"unavailable host fallback");
            game.replay=true;
            Require(!view.Bind(game,Config(retained)) && !game.openOptions,"replay fallback");
            game.replay=false;
            Require(view.Bind(game,Config(retained)) && game.openOptions,"install local options");
            Require(!view.Visible() && !game.options,"lazy initialization");
            Enter(view,true);
            Click(view,"controls_1_rightarr");
            Click(view,"b_cancel");
            Require(!view.Visible() && !game.options && paused && !pause.Requested() &&
                    prefs.ReadInt(key,40)==initial && zoom==before,"cancel and retain prior pause");
            Enter(view);
            Click(view,"controls_2_btn");
            Require(view.Find("dropdown_listbox")->visible,"dropdown open");
            view.Escape();
            Require(view.Visible() && !view.Find("dropdown_listbox")->visible,"dropdown escape");
            Click(view,"controls_4_btn");
            Require(view.Find("scrollbar_down")!=nullptr,"key binding display");
            Click(view,"scrollbar_down");
            if (retained) Require(retained->menu.keyOffset==1 && retained->menu.keyCount>12,"scroll key bindings");
            auto* bar=view.Find("scrollbar");
            Require(bar && bar->kind==ui::Kind::Scroll,"key bindings scrollbar");
            int cx=(bar->rect.x0+bar->rect.x1)/2,cy=bar->rect.y0+5;
            view.Pointer(MET_ButtonPress,cx,cy,1);
            Require(bar->style.widget.Scroll().dragging && view.Pick(-1,-1)==bar,"scroll capture");
            view.CancelPointer();
            Require(!bar->style.widget.Scroll().dragging && !view.Pick(-1,-1),"scroll capture released");
            view.Escape();
            Click(view,"btn_interface");
            Require(!view.Find("interface_5_btn")->enabled,"windowed cursor preference");
            Click(view,"btn_video");
            Click(view,"video_5_btn");
            pause.Toggle();
            Require(view.Find("videoadv_6_btn") && !pause.Requested(),"advanced pause guard");
            view.Escape();
            view.Escape();
            Require(!view.Visible() && !paused && !pause.Requested(),"PC escape back to match");
            Enter(view);
            Click(view,"btn_controls");
            Click(view,"controls_1_rightarr");
            Click(view,"controls_2_btn");
            auto* list=view.Find("dropdown_listbox");
            ClickAt(view,*list,(list->rect.x0+list->rect.x1)/2,list->rect.y0+8);
            Click(view,"btn_sound");
            Script("expectedVolume=(GetOptions('master_volume') or 100)/100-.1");
            Click(view,"sound_1_leftarr");
            Click(view,"sound_2_leftarr");
            Click(view,"sound_3_leftarr");
            Click(view,"sound_4_leftarr");
            Script(R"lua(
assert(math.abs(volume.master-expectedVolume)<.001 and math.abs(volume.music-expectedVolume)<.001)
assert(math.abs(volume.SoundFX-expectedVolume)<.001 and volume.UI==volume.SoundFX)
assert(#played==1 and string.find(played[1],'Frontend_Select'))
assert(math.abs(volume.VO-expectedVolume)<.001 and string.find(preview,'VOC_SC2_COMPUTER'))
assert(#tasks==1 and volumeCalls==5)
tasks[1]()
)lua");
            Click(view,"b_accept");
            Require(!view.Visible() && !pause.Requested() && !paused && !game.options,"accept returns to play");
            Require(GetUserProfileName(L)==name && prefs.ReadInt(key,-1)==initial+5 &&
                    prefs.ReadInt(prefix+"options.screen_edge_pans_main_view",-1)==0 &&
                    prefs.ReadInt(prefix+"options.master_volume",-1)==startVolume-10,"active profile changes");
            Require(!WorldViewSettings::screenEdgeScrollView &&
                    std::abs(zoom-float(initial+5)/100)<.001f,"camera and edge pan console callbacks");
            Script("assert(volumeCalls==10 and oldClock==CurrentTime and oldVolume==SetVolume)");
            Enter(view);
            Click(view,"btn_controls");
            auto* accept=view.Find("b_accept");
            int x=(accept->rect.x0+accept->rect.x1)/2,y=(accept->rect.y0+accept->rect.y1)/2;
            view.Pointer(MET_ButtonPress,x,y,1);
            view.CancelPointer();
            view.Pointer(MET_ButtonRelease,x,y,1);
            Require(view.Visible() && paused,"focus cancellation");
            Click(view,"controls_1_rightarr");
            view.Escape();
            Require(!view.Visible() && prefs.ReadInt(key,-1)==initial+5,"discard after re-open");
        }
        Require(!game.options && !game.openOptions && ui::SceneRuntime::Current()==active &&
                Console::Get().Find("SC_PrimaryAdapter")==command,"release player and preserve launcher");
        Script(R"lua(
assert(UIOptionsSetValue==oldSet and UIOptionsSetValue()=='previous')
assert(UIShowKeyBindings==nil and oldSession==SessionIsActive and oldClock==CurrentTime)
assert(oldPlay==PlaySound and oldVolume==SetVolume and oldConsole==ConExecute)
)lua");
        std::printf("pauseoptions %s %s profile=%s wheel=%d transitions=%d viewport=%ux%u\n",
                    game.campaign?"campaign":"skirmish",retained?"retained":"direct",
                    name.c_str(),initial+5,transitions,unsigned(ui.host.width),unsigned(ui.host.height));
    }
};

void Test() {
    auto& cameras=CameraList::Get();
    {
        Match direct(nullptr,false);
        direct.Check(nullptr,cameras);
    }
    stockfrontend::Context title;
    FrontendOptions panel(Console::Get());
    panel.display.user=title.L;
    panel.windows.primary.prefs=&title.prefs;
    panel.host.lua=title.L;
    panel.host.preferences=&title.prefs;
    title.Script(R"lua(
local prefs=import('/lua/user/prefs.lua')
assert(prefs.CreateProfile('Default'))
assert(prefs.CreateProfile('Local Pilot'))
prefs.SetToCurrentProfile('NetName','Pinned label')
local current=prefs.GetCurrentProfile()
current.options.wheel_sensitivity=50
prefs.SetToCurrentProfile('options',current.options)
)lua");
    for (bool campaign:{false,true}) {
        Match player(&title.prefs,campaign);
        player.Check(&panel,cameras);
        Require(!panel.menu.initialized && panel.menu.values.empty() && panel.display.user==title.L &&
                panel.host.lua==title.L && !panel.host.inGame,"retained options owner restored");
        Require(title.prefs.ReadInt("profile.current",-1)==2 &&
                title.prefs.ReadString("profile.profiles.2.NetName","")=="Pinned label" &&
                title.prefs.ReadInt("profile.profiles.1.options.wheel_sensitivity",-1)==-1,
                "retain selected profile and identity");
    }
    title.Script("assert(import('/lua/user/prefs.lua').GetProfileCount()==2 and GetOptions('wheel_sensitivity')==60)");
}
} // namespace

int main() {
    try {
        std::setvbuf(stdout,nullptr,_IONBF,0);
        Mount mount;
        Test();
        std::puts("pauseoptions passed");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr,"%s\n",error.what());
        return 1;
    }
}
