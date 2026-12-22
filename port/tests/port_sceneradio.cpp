#include "UISceneRadio.h"
#include "sceneradio_fixture.h"

namespace sceneradio {
using namespace Moho;
struct Port {
    ui::Element items[limit+1];
    ui::SceneRadio radio;
    Port() {
        radio.texture=[](ui::Element& e,U slot) { Texture(e.id,slot); };
        radio.actions=[](ui::Element& e,const MauiEvent& evt,const char*,const char*) {
            return Action(e.id,evt.type);
        };
        radio.dispatch=[](ui::Element& e,const MauiEvent& evt) {
            return Send(e.id,evt.type,evt.keyCode,Bits(evt.x),Bits(evt.y));
        };
        for (U j=0;j<=limit;++j) {
            items[j].id=j;
            items[j].kind=j==group?ui::Kind::RadioGroup:ui::Kind::Toggle;
            for (int k=1;k<=23;++k) items[j].events[k].push_back({"test",""});
        }
    }
    void Start() {
        auto& parent=items[group];
        parent.children.clear();
        parent.radioSelection=trial.Initial();
        parent.style.radioAxis=int(trial.Axis());
        parent.style.radioAnimate=trial.Animate();
        for (U i=0;i<trial.Count();++i) {
            auto& e=items[i];
            e.parent=&parent;
            parent.AddChild(&e);
            e.selectionIndex=int(trial.Index(i));
            e.enabled=trial.Enabled(i);
            e.visible=trial.Visible(i);
            e.skipHit=trial.Skip(i);
            e.checked=trial.Checked(i);
            e.buttonState=trial.State(i);
            e.buttonPressed=trial.Pressed(i);
            auto r=trial.Geometry(i);
            e.rect={int(r[0]),int(r[2]),int(r[1]),int(r[3])};
            e.mUnknown18=r[4];e.mUnknown1C=r[5];e.rotation=Float(r[6]);
        }
    }
    bool InputEvent(U i,Input in) {
        MauiEvent e;
        e.type=EMauiEventType(in.type);
        e.keyCode=in.key;
        e.axis=EMauiJoystickAxis(in.axis);
        e.joystickX=std::int16_t(in.dx);e.joystickY=std::int16_t(in.dy);
        e.x=in.x;e.y=in.y;
        return radio.Handle(items[i],e);
    }
    void Refresh(U i) { radio.Refresh(items[i]); }
    void Select(U i,bool notify) { radio.Select(items[i],true,notify); }
    void Step(bool next) { radio.Step(items[group],next); }
    void Enable(bool yes) { radio.Enable(items[group],yes); }
    void Reset() { radio.Reset(items[group]); }
    void Dump() {
        auto& parent=items[group];
        auto* current=radio.Selected(parent);
        Check(current==radio.Find(parent,parent.radioSelection));
        DumpGroup(parent.radioSelection,current?int(current->id):-1,radio.Maximum(parent));
        for (U j=0;j<trial.Count();++j) {
            auto& e=items[j];
            DumpItem(j,e.buttonState,e.buttonPressed,e.checked,e.enabled,
                     {U(e.rect.x0),U(e.rect.x1),U(e.rect.y0),U(e.rect.y1),e.mUnknown18,e.mUnknown1C,Bits(e.rotation)});
        }
    }
};
} // namespace sceneradio
int main(int argc,char** argv) { return sceneradio::Run<sceneradio::Port>(argc,argv); }
