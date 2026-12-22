#include "skirmishpopup_fixture.h"
#include "../src/moho/SkirmishPlayerMenu.h"

namespace skirmishpopup {
using namespace Moho;
struct Native {
    ui::Scene scene;
    ui::Element items[Count];
    SkirmishPlayerMenuHost host;
    SkirmishPlayerMenu menu{host};
    ui::Element* focus=nullptr;
    U IdOf(ui::Element* e) { return e?U(e-items):Count; }
    Native() {
        Check(!menu.active && !menu.added && !menu.initialized && menu.mode==0);
        scene.active=trial.Active();
        scene.visible=trial.Visible();
        for (U j=0;j<Count;++j) {
            auto& w=items[j];
            w.name=Name(j);
            w.visible=trial.ControlVisible(j);
            if (j<Left) {
                int row=int(j);
                w.kind=ui::Kind::Button;
                w.selectionIndex=row;
                w.SetParent(&items[Group]);
                w.rect={10,row*20,110,row*20+18};
                w.buttonState=trial.InitialState(j);
            }
            if (trial.Has(j)) scene.AddLayer(w);
        }
        host.controller=trial.Controller();
        host.load=[&](const char* alias,const char* name) {
            mainmenu::Load(alias,name);
            return &scene;
        };
        host.remove=mainmenu::Remove;
        host.bind=[](const char* name,SkirmishPlayerAction action) { mainmenu::Add(name,U(action)); };
        host.unbind=mainmenu::Drop;
        host.transitions.show=[](ui::Scene&) { mainmenu::Transition(true); };
        host.transitions.hide=[](ui::Scene&) { mainmenu::Transition(false); };
        host.backSound=host.selectionSound=Play;
        host.refresh=[&](ui::Element& e) { Refresh(IdOf(&e),e.buttonState); };
        focus=trial.InitialFocus()?items+Previous:nullptr;
        host.currentFocus=[&] { return focus; };
        host.focus=[&](ui::Element* e) { focus=e;Focus(IdOf(e)); };
        host.applyPlayer=[](const GSMPlayerData& p) { Apply(p.mUnknown10,p.mUnknown28,p.mUnknown2A); };
        host.removeSeat=RemoveSeat;
        host.display=[&] { Display(menu.mode,menu.player.mUnknown10,menu.added); };
        host.cycle=Cycle;
    }
    void Initialize() { menu.Initialize(); }
    void Activate(bool on) { menu.Activate(on); }
    void Open() {
        GSMPlayerData p;
        p.mUnknown10=trial.Index();
        p.mUnknown28=static_cast<unsigned char>(trial.Slot());
        p.mUnknown2A=trial.Human();
        menu.Open(int(trial.Mode()),p,trial.Added());
    }
    void Select(U row) { menu.Select(items+row); }
    void Motion(int type,int axis,int x,int y,int dx,int dy) {
        MauiEvent event;
        event.type=EMauiEventType(type);
        event.axis=EMauiJoystickAxis(axis);
        event.joystickX=std::int16_t(x);
        event.joystickY=std::int16_t(y);
        event.sampleX=std::int16_t(dx);
        event.sampleY=std::int16_t(dy);
        Check(menu.Dispatch(SkirmishPlayerAction::Analog,event));
    }
    bool Button(int type,U key) {
        MauiEvent event;
        event.type=EMauiEventType(type);
        event.button=EMauiJoystickButton(key);
        return menu.Dispatch(SkirmishPlayerAction::Button,event);
    }
    void CancelAdded() { menu.CancelAdded(); }
    void Dump() {
        U mask=0;
        for (U j=0;j<Count;++j) if (items[j].visible) mask|=1u<<j;
        State(menu.initialized,menu.active,scene.visible,IdOf(menu.previousFocus),IdOf(menu.selected),mask);
    }
    void Shutdown() { menu.Shutdown();Check(!menu.initialized); }
};
} // namespace skirmishpopup
int main(int argc,char** argv) {
    return skirmishpopup::Run<skirmishpopup::Native>(argc,argv);
}
