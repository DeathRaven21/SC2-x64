#include "../src/moho/GamePauseMenu.h"
#include "../src/moho/GameSessionManager.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SessionExit.h"
#include "../src/moho/UISceneRadial.h"
#include "gamemenu_fixture.h"

namespace gamemenu {
using namespace Moho;
using namespace Moho::ui;

struct Native {
    Scene scene,options;
    Element items[5],world;
    SceneActions table;
    GamePauseHost host{table};
    GamePauseMenu menu{host};
    LuaInitGroups groups;
    GamePauseBinding binding{groups,&menu};
    ScriptState vm;
    Trial plan{};
    U current=0;
    SessionPhase phase;
    std::unique_ptr<SessionExit> exit;
    std::shared_ptr<GameSessionManager> match,campaign;
    std::function<void()> confirm;
    bool input=true;
    Native() {
        auto* f=groups.user.First();
        Check(f && !f->Next());
        std::printf("%s %s %s\n",f->Name(),f->Category(),f->Help());
        groups.user.Apply(vm.Get());
        host.options=&options;
        host.worldFocus=&world;
        host.phase=&phase;
        host.load=[this](const char* alias,const char* name){
            Check(std::string(alias)=="ingame_menu" && std::string(name)==alias);
            Mark('l');return &scene;
        };
        host.remove=[](const char* alias){ Check(std::string(alias)=="ingame_menu");Mark('r'); };
        host.transitions.hide=[](Scene&){ Mark('V',0); };
        host.transitions.show=[](Scene&){ Mark('V',1); };
        host.focus=[this](Element* e){ Check(e==&world || e==items+4);Mark('F',e!=&world); };
        host.refresh=[this](Element& e){ Mark('D',U(&e-items)); };
        host.gestures=[](bool on){ Mark('G',on); };
        host.worldInput=[this](bool on){ input=on; };
        host.pause=[] { Mark('P'); };
        host.resume=[] { Mark('R'); };
        host.hideScoreboard=[] { Mark('B'); };
        host.current=[this]{ return current==1?match.get():current==2?campaign.get():nullptr; };
        host.files=[](bool load,bool single){ Mark('S',load+2*single); };
        host.openOptions=[] { Mark('O'); };
        host.localize=Localize;
        host.dialog=[this](const DialogRequest& request) {
            Check(request.pause && !request.tutorial && !request.waiting && !request.labels[2]);
            Check(request.callbacks[0] && !request.callbacks[1] && !request.callbacks[2]);
            confirm=request.callbacks[0];
            Dialog(request.text,request.labels[0],request.labels[1],plan.Action()==5);
        };
        host.summary=[] { Mark('Y'); };
    }
    void Begin(Trial trial) {
        plan=trial;
        current=plan.Manager();
        input=true;confirm={};
        phase={};phase.phase=int(plan.Phase());phase.canRestart=plan.CanRestart();
        exit=std::make_unique<SessionExit>(phase);
        host.exit=exit.get();
        GSMGameData game;
        game.mUnknownD1=plan.InhibitRestart();
        match=GameSessionManager::Create(game,0);
        game.mUnknownDD=true;
        campaign=GameSessionManager::Create(game,0);
        options.visible=plan.Options();
        scene=Scene{};
        scene.visible=plan.Ready();
        scene.active=plan.Active();
        host.controller=plan.Pad();host.scoreboard=plan.Score();
        host.multiplayer=plan.Multi();host.replay=plan.Replay();
        host.hidden=plan.Hidden();host.hasArmy=plan.Army();
        host.hasSession=plan.Session();host.scenarioName=scenarios[plan.Scenario()];
        host.eject={};host.stopRecording={};host.quit={};
        if (plan.Driver()) {
            host.eject=[] { Mark('E'); };
            host.stopRecording=[] { Mark('A'); };
            host.quit=[] { Mark('Q'); };
        }
        for (U i=0;i<5;++i) {
            items[i].name=widgets[i];
            items[i].visible=items[i].enabled=true;
            if (plan.Controls(i)) scene.AddLayer(items[i]);
        }
        items[4].style.widget.Radial().sectors=8;
        Check(menu.Initialize() && menu.Panel()==&scene && table.Size()==(plan.Pad()?8:7));
        Check(items[4].style.widget.Radial().sectors==(plan.Pad()&&plan.Controls(4)?12:8));
    }
    void Show(bool state) { menu.Show(state); }
    void Toggle() {
        Check(!vm.Run("assert(UIToggleMainMenu(28)==28)","@toggle"));
        host.hasSession=true;
        menu.Toggle();
    }
    void Inspect() {
        U enabled=0;
        for (U i=0;i<3;++i) enabled|=U(items[i].enabled)<<i;
        Result(scene.visible,menu.Requested(),enabled,items[3].visible,input,U(phase.phase),exit->Pending());
    }
    bool Press() {
        MauiEvent event;
        event.type=plan.ControllerBack()?MET_JoystickButtonRelease:MET_JoystickButtonPress;
        event.keyCode=int(plan.Key());
        event.button=plan.ControllerBack()?EMJB_B:EMJB_A;
        return table.Dispatch(items[0],event,actions[plan.Action()],plan.Extra()?"long action payload":"");
    }
    void Confirm() {
        if (!confirm) return;
        current=plan.ConfirmManager();
        confirm();
    }
    void End() {
        menu.Shutdown();
        Check(!menu.Panel() && !table.Size());
        if (confirm) {
            auto before=phase.phase;
            bool requested=exit->Pending();
            confirm();
            Check(before==phase.phase && requested==exit->Pending());
        }
    }
    ~Native() {
        // A borrowed scene stays owned by the painter. A prior action
        // with the same name remains bound when the menu detaches.
        host.controller=false;host.transitions={};
        host.remove=[](const char*){ std::abort(); };
        table.Bind("RequestResumeGame",[](Element&,const MauiEvent&,const std::string&){ return true; });
        menu.Attach(scene);
        Check(!scene.visible && table.Size()==7);
        menu.Shutdown();
        Check(table.Size()==1);
        binding.menu=nullptr;
        Check(!vm.Run("UIToggleMainMenu()","@detached"));
    }
};
} // namespace gamemenu

int main(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    return gamemenu::Run<gamemenu::Native>(argc,argv);
}
