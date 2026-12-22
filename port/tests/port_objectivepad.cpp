#include "objectivepanel_native.h"
#include "objectivepad_fixture.h"
#include "../src/moho/MauiEvent.h"

namespace objectivepad {
struct Native : objectivepanel::Native {
    ui::ObjectiveController pad;
    ui::Scene other;
    explicit Native(U i) : objectivepanel::Native(i) {
        for (int k=0;k<Count;++k) {
            controls[k].name=ControlName(k);
            controls[k].enabled=true;
        }
        hud.controller=true;
        host.controller=&pad;
        pad.navigation=false;
        pad.locked=i%5==1;
        pad.current=i%3?controls+Nav:nullptr;
        other.visible=i%3!=2;
        other.active=i%5!=4;
        pad.secondary=i%4!=2?&other:nullptr;
        pad.secondaryActive=i%3!=2;
        pad.focus=[&](ui::Element* e) { Focused(int(e-controls)); };
        pad.gestures=Gestures;
        pad.select=[&](ui::Element& e,bool yes) {
            Checked(int(&e-controls),yes);
            e.checked=yes;
        };
        pad.pause=Pause;
        host.refreshButton=[&](ui::Element& e) { Refresh(int(&e-controls),e.enabled); };
        host.openResearch=objectivedetail::Open;
        host.transitions.hide=[&](ui::Scene& scene) {
            (&scene==&other?Secondary:mainmenu::Transition)(false);
        };
        host.transitions.show=[&](ui::Scene& scene) {
            (&scene==&other?Secondary:mainmenu::Transition)(true);
        };
    }
    void Initialize() { Check(panel.Initialize()); }
    void Dispatch(int action,int button,int type,int y,int axis,bool source) {
        MauiEvent event;
        event.type=EMauiEventType(type);
        event.button=EMauiJoystickButton(button);
        event.joystickY=std::int16_t(y);
        event.axis=EMauiJoystickAxis(axis);
        Check(panel.Dispatch(ui::ObjectiveAction(7+action),event,source?controls+Details:nullptr));
    }
    void Dump() {
        objectivepanel::Native::Dump();
        U checked=0,enabled=0;
        for (int j:{int(Button),Button+1,Button+2,Button+3,int(Row),Row+1,Row+2}) {
            checked=2*checked+unsigned(controls[j].checked);
            enabled=2*enabled+unsigned(controls[j].enabled);
        }
        Flags(pad.navigation,panel.selectedResearch,panel.researchCount,other.visible,
              pad.secondaryActive,pad.secondaryAllowed,pad.current?int(pad.current-controls):-1,
              checked,enabled);
    }
    void Stop() {
        objectivepanel::Native::Stop();
        Check(!pad.navigation);
    }
};
} // namespace objectivepad
int main(int argc,char** argv) { return objectivepad::Exercise<objectivepad::Native>(argc,argv); }