#include "../src/moho/HudGroups.h"
#include "../src/moho/Console.h"
#include "../src/moho/MauiEvent.h"
#include "hudgroups_fixture.h"

namespace hudgroups {
using namespace Moho;
using namespace Moho::ui;
struct Native {
    Scene scene;
    Element items[7],world;
    SceneActions actions;
    Console console;
    CConFunc command{console,"UI_SelectByCategory","",[](const ConsoleArgs& args) {
        std::string line;
        for (auto& arg:args) { if (!line.empty()) line+=" ";line+=arg; }
        Text(line.c_str());
    }};
    HudGroupsHost host{actions};
    std::unique_ptr<HudGroups> groups;
    bool input=false;
    Native() {
        host.worldFocus=&world;
        host.console=&console;
        host.clear=[] { Mark('C'); };
        host.load=[this](const char* alias,const char* name){
            Check(std::string(alias)=="group_selection" && std::string(name)==alias);
            Mark('L');return &scene;
        };
        host.remove=[](const char* alias){ Check(std::string(alias)=="group_selection");Mark('R'); };
        host.transitions.hide=[](Scene&){ Mark('V',0); };
        host.transitions.show=[](Scene&){ Mark('V',1); };
        host.focus=[this](Element* e) {
            Check(e==&world || e==items || !e);
            Mark('F',e==&world?0:e?1:2);
        };
        host.gestures=[](bool on){ Mark('G',on); };
        host.worldInput=[this](bool on){ input=on; };
        host.label=[this](Element& e,const std::string& value){ Check(&e==items+1);Text(value.c_str()); };
        host.localize=Localize;
    }
    void Begin(Trial t) {
        groups=std::make_unique<HudGroups>(host);
        input=false;
        host.controller=t.Pad();
        host.hidden=t.Hidden();
        scene=Scene{};
        scene.visible=t.Visible();scene.active=t.Active();
        for (U i=0;i<7;++i) {
            items[i].name=names[i];items[i].visible=true;
            if (t.Present(i)) scene.AddLayer(items[i]);
        }
        groups->Initialize();
        if (t.Extra()) groups->Initialize();
        Check(bool(groups->Panel())==t.Pad() && actions.Size()==U(t.Pad()));
    }
    void Seed(U mask) {
        for (U i=0;i<3;++i) groups->Set(HudGroups::Group(i),mask&(1u<<i));
    }
    void Inspect() {
        U mask=0,visible=0;
        for (U i=0;i<3;++i) mask|=U(groups->Get(HudGroups::Group(i)))<<i;
        for (U i=0;i<7;++i) visible|=U(items[i].visible)<<i;
        State(groups->Requested(),groups->First(),mask,input,visible);
    }
    void Press(U type,U button,U mods) {
        MauiEvent e;
        e.type=EMauiEventType(type);e.button=EMauiJoystickButton(button);e.modifiers=mods;
        Check(!actions.Dispatch(items[0],e,action,"controller action argument"));
    }
    void Show(bool on) { groups->Show(on); }
    void Clear() { groups->ClearSelection(); }
    void End() {
        groups->Shutdown();
        Check(!actions.Size() && !groups->Panel());
        groups.reset();
    }
};
} // namespace hudgroups

int main(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    return hudgroups::Run<hudgroups::Native>(argc,argv);
}
