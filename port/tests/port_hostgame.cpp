#include "HostGameMenu.h"
#include "hostgame_fixture.h"

namespace hostgame {
using namespace Moho;
static void ShowArgs(const char* label,const FrontendSessionArgs& args) {
    Check(!args.mUnknown56 && !args.mUnknown57 && !args.mUnknown58);
    Args(label,args.mUnknown00.c_str(),args.mUnknown1C.c_str(),args.mUnknown38.c_str(),
         args.mUnknown54+2*args.mUnknown55);
}
struct Port {
    HostGameMenuHost host;
    ui::Scene scene;
    ui::Element items[Count];
    ui::Element* focused=nullptr;
    std::unique_ptr<HostGameMenu> menu;
    int result=0;
    bool dlc=false;
    std::recursive_mutex mutex;
    Port() {
        for (int i=0;i<Count;++i) {
            items[i].name=names[i];
            if (i>=Title && i<=Description) items[i].kind=ui::Kind::Edit;
            scene.AddLayer(items[i]);
        }
        host.load=[&](const char* key,const char* name) { mainmenu::Load(key,name);return &scene; };
        host.remove=mainmenu::Remove;
        host.transitions.show=[](auto&) { mainmenu::Transition(true); };
        host.transitions.hide=[](auto&) { mainmenu::Transition(false); };
        host.bind=[](const char* name,HostGameAction id) { mainmenu::Add(name,U(id)); };
        host.unbind=mainmenu::Drop;
        host.mainMenu=[](bool yes) { Service("main",yes); };
        host.frameUpdates=[](bool yes) { Service("frame",yes); };
        host.localize=Lookup;
        host.displayName=[] { return trial.User(); };
        host.keyboardFocus=[&] { return focused; };
        host.acquire=[&](ui::Element& e) { Keyboard("get",e.name.c_str());focused=&e; };
        host.release=[&](ui::Element& e) { Keyboard("drop",e.name.c_str());if (focused==&e) focused=nullptr; };
        host.selectAll=[](ui::Element& e) { Check(e.name==names[Title]);std::printf(" select"); };
        host.controlEvent=[](ui::Element& e,const MauiEvent& event) {
            Check(event.x==-1 && event.y==-1 && !event.keyCode && event.button==EMJB_None);
            CheckEvent(e.name.c_str(),e.checked,event.type);
            return false;
        };
        host.refreshToggle=[](auto&) { std::printf(" toggle"); };
        host.refresh=[](ui::Element& e) { Check(e.name==names[Submit]);Service("submit",e.enabled); };
        host.dlcEnabled=&dlc;
        host.loadSetup=[](bool yes,bool dlc) { Check(yes);Service("setup",dlc); };
        host.openSession=[](const FrontendSessionArgs& args,int mode) {
            Check(mode==2);
            ShowArgs("open",args);
            return trial.Open();
        };
        host.dialog=[](const DialogRequest& prompt) {
            Check(prompt.pause && !prompt.tutorial && !prompt.waiting && !prompt.labels[1] && !prompt.labels[2]);
            Prompt(prompt.text,prompt.labels[0],bool(prompt.callbacks[0]));
        };
        host.closeDialog=[] { std::printf(" close"); };
        host.cancelHost=[] {};
        host.startHost=[] { std::printf(" start"); };
        host.cancelSession=[] { std::printf(" cancel"); };
        host.skirmish=[](bool active,int mode,int extra,const FrontendSessionArgs& args) {
            Check(active && mode==2 && !extra);
            ShowArgs("skirmish",args);
        };
        host.sessionMutex=&mutex;
        host.sessionResult=&result;
    }
    void Start() {
        focused=nullptr;
        result=trial.Result();
        dlc=trial.DLC();
        host.controller=trial.Controller();
        host.catalogReady=trial.Ready();
        scene.visible=trial.Visible();
        scene.active=trial.Active();
        items[Submit].enabled=trial.Enabled();
        items[Lock].checked=items[Private].checked=true;
        items[LockMark].visible=items[PrivateMark].visible=true;
        for (int i=Title;i<=Description;++i) items[i].style.text="old";
        menu=std::make_unique<HostGameMenu>(host);
        if (trial.i&1) menu->Initialize();
    }
    void EditValues() {
        items[Title].style.text=trial.Name();
        items[Key].style.text=trial.Value();
        items[Description].style.text=trial.About();
        items[Lock].checked=trial.Marked();
        items[Submit].enabled=trial.Enabled();
    }
    void Request() { menu->Request(); }
    void Activate(bool yes) { menu->Activate(yes); }
    void Update() { menu->Update(); }
    bool Dispatch(Action action,Item source,U code) {
        MauiEvent event;
        event.keyCode=code;
        event.modifiers=trial.Modifiers();
        return menu->Dispatch(HostGameAction(action),items[source],event);
    }
    void Dump() {
        auto mask=items[Submit].enabled+2*items[Lock].checked+4*items[LockMark].visible+
                  8*items[Private].checked+16*items[PrivateMark].visible;
        Status(menu->initialized,menu->active,menu->pending,scene.visible,mask,result);
        Args("fields",items[Title].style.text.c_str(),items[Key].style.text.c_str(),
             items[Description].style.text.c_str(),0);
        ShowArgs("settings",menu->settings);
    }
    void Stop() { menu->Shutdown();Check(!menu->menu && !menu->initialized);menu.reset(); }
};
} // namespace hostgame
int main(int argc,char** argv) { return hostgame::Run<hostgame::Port>(argc,argv); }
