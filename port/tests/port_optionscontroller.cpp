#include "optionscontroller_fixture.h"
#include "../src/moho/OptionsMenu.h"
#include "../src/moho/UIDialog.h"
#include "../src/moho/UserPrefs.h"

namespace optionscontroller {
using namespace Moho;
struct Native {
    CUserPrefs prefs;
    OptionsMenuHost host;
    OptionsMenu menu{host};
    ui::Scene top,page;
    ui::Element parent,controls[2*rows],front,game;
    int state[rows]{};
    bool navigation=false;
    std::function<void()> confirm;
    Native() {
        host.controller=true;
        host.preferences=&prefs;
        prefs.save=[](const CUserPrefs&) { Save(); };
        host.selectionSound=host.backSound=Sound;
        host.loadValues=Load;
        host.localize=Lookup;
        host.navigation=&navigation;
        host.highlight=[&](ui::Element& e,int n) {
            int& s=state[&e-controls];
            bool changed=s!=n;
            s=n;
            return changed;
        };
        host.refresh=[&](ui::Element& e) {
            int id=int(&e-controls);
            Highlight(id,state[id]);
        };
        host.transitions.show=[&](ui::Scene& s) { Check(&s==&top);Return(true); };
        host.transitions.hide=[&](ui::Scene& s) { Check(&s==&page);Return(false); };
        host.dialog=[&](const DialogRequest& request) {
            Check(request.pause && !request.waiting && !request.tutorial);
            Check(request.callbacks[0] && !request.callbacks[1] && !request.callbacks[2] && !request.labels[2]);
            Ask(request.text,request.labels[0],request.labels[1]);
            confirm=request.callbacks[0];
        };
        host.controlEvent=[&](ui::Element& button,const MauiEvent& event) {
            Check(int(event.type)==22 && event.x==-1 && event.y==-1);
            return Press(int(&button-controls));
        };
        menu.menu=&top;
        front.name="g_frontend";
        game.name="g_ingame";
        top.AddLayer(front);
        top.AddLayer(game);
        for (int j=0;j<2*rows;++j) {
            auto& w=controls[j];
            w.name=Name(j);
            page.AddLayer(w);
            if (j>=rows) { w.userData=j-rows;continue; }
            w.SetParent(&parent);
            w.selectionIndex=j;
            w.rect={10,20*j,110,20*j+18};
            auto& v=menu.values.emplace_back();
            v.type=OptionsMenu::Type::Number;
            v.group=groups[j];
            v.defaultIndex=j%3;
            v.choices.resize(3);
        }
    }
    void Start() {
        confirm={};
        prefs.SetLocation("",trial.File()?"fixture":"");
        host.blockPreferenceSave=trial.Corrupt();
        top.visible=false;
        page.visible=navigation=true;
        menu.page=&page;
        menu.selected=controls+trial.Selected();
        for (int j=0;j<rows;++j) {
            controls[j].kind=trial.Button(j)?ui::Kind::Button:ui::Kind::Label;
            controls[j].visible=trial.Visible(j);
            state[j]=j==trial.Selected();
            auto& v=menu.values[j];
            v.changed=v.pending=false;
            v.index=trial.Index(j);
        }
    }
    bool Analog(Motion m,int type,int axis) {
        MauiEvent event;
        event.type=EMauiEventType(type);
        event.axis=EMauiJoystickAxis(axis);
        event.joystickX=m.x;event.joystickY=m.y;event.sampleX=m.dx;event.sampleY=m.dy;
        return menu.Dispatch(OptionsAction::Analog,event,nullptr);
    }
    bool Button() {
        MauiEvent event;
        event.type=EMauiEventType(trial.Type());
        event.button=EMauiJoystickButton(trial.Key());
        return menu.Dispatch(OptionsAction::Button,event,nullptr,trial.Argument());
    }
    void Dump() {
        State(int(menu.selected-controls),page.visible,top.visible,navigation);
        for (auto& v:menu.values) std::printf(" %d%d",v.index,int(v.changed));
    }
    void Confirm() { if (confirm) confirm(); }
};
} // namespace optionscontroller
int main(int argc,char** argv) { return optionscontroller::Run<optionscontroller::Native>(argc,argv); }
