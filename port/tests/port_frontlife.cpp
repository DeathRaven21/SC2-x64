#include "FrontendBindings.h"
#include "FrontendLifecycle.h"
#include "UIFrontEnd.h"
#include "LoadingScreen.h"
#include "MauiCursorLua.h"
#include "D3DResources.h"
#include "GSMConnection.h"
#include "GameSessionManager.h"
#include "UserPrefs.h"
#include "SessionExit.h"
#include "UISceneConsole.h"
#include "UISceneMovie.h"
#include "sound_events.h"
#include "scenemovie_native.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "uiscene_fixture.h"
#include "frontlife_fixture.h"
extern "C" {
#include <lua.h>
}

namespace frontlife {
using namespace Moho;
struct Audio : soundtest::Event {
    void Stop(bool flag) override { frontlife::Stop(flag); }
};
struct Resources : ID3DDeviceResources {
    CursorSheet LoadTexture(const char*,ResourceWatcher*,bool) override { std::abort(); }
    CursorSheet LoadCachedTexture(const char*,ResourceWatcher*,bool) override { std::abort(); }
};
struct Native {
    Audio audio;
    CUserPrefs prefs;
    ScriptState vm;
    Resources resources;
    MauiCursorHost cursorHost{resources};
    MauiCursorLua cursors{vm.Get(),cursorHost};
    uiscene::Memory io;
    ui::SceneDisplay display;
    ui::SceneRuntime runtime{io,display};
    SessionPhase phase;
    SessionExit session{phase};
    FrontendHost host{runtime,session,prefs,vm.Get()};
    UIFrontEnd front;
    LoadingScreenHost loadingHost{runtime,session,vm.Get()};
    LoadingScreen loading{loadingHost};
    scenemovie::Sample sample{trial};
    MauiMovieHost movieHost{nullptr,[this]{return std::make_unique<scenemovie::Player>(sample);}};
    std::unique_ptr<ui::SceneMovie> playback;
    bool leaderboard=true,main=false,changed=false,options=false,ready=false;
    FrontendLifecycle manager{front,host};
    LuaInitGroups groups;
    FrontendBindings bindings{groups,front,manager};
    bool enabled=false;

    void Panel(FrontendPanel& panel,int index) {
        panel.initialize=[index] { Init(index); };
        panel.shutdown=[index] { Shutdown(index); };
        panel.activate=[index](bool flag) { Activate(index,flag); };
    }
    static void Popup(FrontendPanel& panel,const char* name,const char* axis,const char* button) {
        panel.shutdown=[name,axis,button] { Drop(axis);Drop(button);Remove(name); };
    }
    Native() {
        (void)&uiscene::Generate;
        Check(!vm.Run(Script()+"\ninput="+Preferences(),"@frontend"));
        lua_getglobal(vm.Get(),"input");
        prefs.WriteObject("profile",LuaObject(vm.Get(),-1));
        lua_pop(vm.Get(),1);
        uiscene::Packed data;
        data.Space(152);
        Put(data.raw,0,1280);
        Put(data.raw,4,720);
        auto p=data.Space(108);
        Put(data.raw,16,1);
        data.Link(20,p);
        data.Link(p+16,data.Space(28));
        data.String(p+20,Movie()?"movie":"other");
        data.String(p+24,"");
        Put(data.raw,p+28,51);
        Put(data.raw,p+32,1);
        io.data=data.Finish();
        front.profileChanged=ProfileChange();
        front.networkLost=NetworkLost();
        front.dlcEnabled=InitialDLC();
        front.movie=[this](ui::Element& e) {
            if (!playback) playback=std::make_unique<ui::SceneMovie>(e,&movieHost);
            return playback.get();
        };
        if (Loading()) {
            loadingHost.controller=Controller();
            loadingHost.play=[](const char*,SoundHandle&) {};
            loading.Initialize("");
            loading.Activate(true);
            loadingHost.command=Command;
            host.loading=&loading;
        }
        host.mainActive=&main;
        host.skirmishChanged=&changed;
        lua_newtable(vm.Get());
        cursors.Set(&cursors.Create(LuaObject(vm.Get(),-1),false));
        lua_pop(vm.Get(),1);
        host.cursor=[this] { return cursors.Current(); };
        host.leaderboardInitialized=&leaderboard;
        host.dlcAvailable=Available();
        host.controller=Controller();
        host.lightsEnabled=Lights();
        host.color=Color;
        host.commit=UpdateLights;
        host.moveLegacy=Transfer;
        if (Maps()) host.refreshMaps=MapsChanged;
        host.deviceLoad=[this](bool value) { Load(value,cursors.Current()->mJoystickVisible); };
        host.localize=Lookup;
        host.showDialog=[](const DialogRequest& r) {
            Check(!r.labels[1] && !r.labels[2] && !r.callbacks[0] && !r.tutorial && !r.waiting);
            Warning(r.text,r.labels[0],r.pause);
        };
        host.reverb=Reverb;
        host.play=[this](const char* name,SoundHandle& handle) {
            Sound(name);
            if (HasMusic()) handle.event=&audio;
        };
        Panel(host.main,1);
        Panel(host.live,2);
        Panel(host.browser,3);
        Panel(host.options,4);
        Panel(host.movies,5);
        Panel(host.hostGame,6);
        Panel(host.saves,7);
        Panel(host.replays,8);
        Panel(host.ranked,9);
        Panel(host.skirmish,10);
        Panel(host.dialog,11);
        Panel(host.campaign,12);
        Panel(host.matchmaking,13);
        host.main.activate=[this](bool value) {
            Check(host.defaultFocus==&front.layer && runtime.ticks.focus==&front.layer);
            Check(!runtime.textures.collecting && front.background && bool(front.rings)==Controller());
            Activate(1,value);
            main=value;
        };
        host.main.shutdown=[this] {
            Check(!runtime.ticks.focus && host.defaultFocus && !front.background && !front.rings);
            playback.reset();
            Shutdown(1);
        };
        host.main.initialize=[this] {
            Check(runtime.textures.collecting && !loading.Visible() && !loading.panel);
            Init(1);
        };
        host.options.initialize=[this] { Init(4);ready=true; };
        host.options.activate=[this](bool show) {
            if (!ready) host.options.Initialize();
            if (show!=options) Activate(4,options=show);
        };
        host.closeSkirmish=[] { Activate(10,false); };
        host.loadOptions=[] { Init(14); };
        host.markChanged=Mark;
        host.saveOptions=Save;
        host.hostGame.shutdown=[this] {
            Check(!host.defaultFocus);
            if (!Controller()) { Shutdown(6);Remove("mp_host"); }
        };
        Popup(host.playerOptions,"skirmish_player_options","FrontendPopupAnalogHandler","FrontendPopupButtonHandler");
        Popup(host.exclusions,"skirmish_exclusions","FrontendPopupAnalogHandler","FrontendPopupButtonHandler");
        Popup(host.leaderboards,"leaderboards","LeaderboardJoystickAnalogHandler","LeaderboardJoystickButtonHandler");
        Popup(host.searchOptions,"custom_game_options","SearchOptionsAnalogHandler","SearchOptionsButtonHandler");
        host.customAI.shutdown=[] { Remove("custom_ai"); };
    }
    void Initialize() {
        front.sessions->Set(GameSessionManager::Create());
        bindings.useNewFrontend=[this] { return enabled; };
        if (!trial) for (auto* form=groups.user.First();form;form=form->Next())
            std::printf(" %s:%s:%s",form->Name(),form->Category(),form->Help());
        groups.user.Apply(vm.Get());
        Check(!vm.Run("if UIFrontEndInit('sentinel')~='sentinel' or UIFrontEndShutdown()~=UIFrontEndShutdown then fail() end","@noop"));
        Check(front.sessions->Stored() && !front.Active());
        enabled=true;
        if (trial%3==0) Check(!vm.Run("UIFrontEndInit()","@init"));
        else bindings.Activate(true);
        Check(!front.sessions->Stored());
    }
    void Exit(int reason) {
        front.SetActive(InFront());
        main=MainOpen();
        ready=HasOptions();
        options=OptionsOpen();
        if (Current()) {
            auto transport=std::make_shared<GameSessionManager::Transport>();
            transport->trimPlayers=[](const auto&) { std::printf(" trim"); };
            auto link=std::make_shared<GSMConnection>();
            front.sessions->connection=link;
            auto gsm=GameSessionManager::Create();
            gsm->SetTransport(transport);
            front.sessions->Set(gsm);
            Check(link->Attach(gsm.get()));
        }
        session.Request(reason,true);
    }
    void End() {
        enabled=false;
        Check(!vm.Run("UIFrontEndShutdown('sentinel')","@noop") && session.GameCallback());
        enabled=true;
        if (trial%3==0) Check(!vm.Run("UIFrontEndShutdown()","@shutdown"));
        else bindings.Activate(false);
        Check(!session.GameCallback() && runtime.stack.Entries().empty() && !leaderboard);
        session.Request(4,true);
    }
    void Show() {
        display.NotifyUpdate();
        Check(!lua_gettop(vm.Get()) && !lua_gettop(prefs.State()));
        Inspect(front.Active(),manager.MainActive(),front.background,front.rings,front.dlcEnabled,cursors.Current()->mJoystickVisible,
                changed,
                host.defaultFocus,session.GameCallback(),front.sound.event,front.profileChanged,front.networkLost,
                host.currentColor,host.targetColor);
        lua_getglobal(vm.Get(),"created");
        Check(lua_tointeger(vm.Get(),-1)==int(!Profile()));
        lua_pop(vm.Get(),1);
    }
};
} // namespace frontlife
int main(int argc,char** argv) { return frontlife::Run<frontlife::Native>(argc,argv); }
