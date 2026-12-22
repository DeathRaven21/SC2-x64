#include "UISceneRadial.h"
#include "UISceneConsole.h"
#include "UISceneStack.h"
#include "UISceneTicks.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "sceneradial_fixture.h"

namespace sceneradial {
using namespace Moho;
using namespace Moho::ui;
struct Native {
    SceneStackHost host;
    SceneStack stack;
    Scene* scene;
    SceneTicks ticks;
    Element& group;
    SceneRadial& wheel;

    static Element& Root(Scene* scene) {
        Check(scene && scene->Find(root));
        return *scene->Find(root);
    }
    explicit Native(Memory& io,Data d)
        : host(io),stack(host),scene(stack.Load("fixture","fixture")),group(Root(scene)),
          wheel(group.style.widget.Radial()) {
        Check(group.kind==Kind::Radial && group.visible && group.children.size()==d.Count());
        Check(wheel.mode==d.Mode() && wheel.retain==d.Retain() && wheel.allowX && wheel.sectors==8);
        Check(wheel.selected==-1 && !wheel.x && !wheel.y && !wheel.sampleX && !wheel.sampleY);
        Check(wheel.pointerId==d.Indicator(arrow) && wheel.sectorId==d.Indicator(highlight));
        Check(scene->Find(hand)->parent==scene->Find(arrow));
        stack.Update(.25f);
        for (U i=1;i<=maxItems;++i) {
            auto* item=scene->Find(i);
            Check(item && item->selectionIndex==d.Child(i));
            item->kind=d.Button(i)?Kind::Button:Kind::Group;
            item->enabled=d.Enabled(i);
        }
        wheel.selected=d.Initial();
        wheel.sectors=d.Sectors();
        wheel.allowX=d.AllowX();
        auto copy=group;
        Check(copy.style.widget.GetRadial()!=&wheel);
        copy.style.widget.Radial().sectors=-1;
        Check(wheel.sectors==d.Sectors());
        ticks.handle=[](Element& e,const MauiEvent& v) {
            return Receive(e.id,v.type,v.button,v.keyCode,v.modifiers,Bits(v.x),Bits(v.y),v.sampleX,v.sampleY);
        };
    }
    bool Input(int type,int button,int axis,Stick s) {
        MauiEvent e;
        e.type=EMauiEventType(type);
        e.x=42.5f;e.y=-13.25f;
        e.keyCode=19;e.modifiers=3;
        e.axis=EMauiJoystickAxis(axis);
        e.joystickX=s.x;e.joystickY=s.y;e.sampleX=s.sx;e.sampleY=s.sy;
        e.button=EMauiJoystickButton(button);
        return wheel.Handle(group,scene,ticks,e);
    }
    bool Set(Stick s) { return wheel.SetStick(group,scene,ticks,s.x,s.y,s.sx,s.sy); }
    bool Reapply() { return wheel.Reapply(group,scene,ticks); }
    void Highlight() { wheel.Highlight(group,scene,ticks); }
    void ReportState() {
        auto* item=wheel.Current(group);
        Check(item==wheel.Find(group,wheel.selected));
        auto* a=scene->Find(arrow);
        auto* b=scene->Find(highlight);
        Report(wheel.selected,item?item->id:0,wheel.x,wheel.y,wheel.sampleX,wheel.sampleY,
               a->visible,b->visible,scene->Find(hand)->visible,Bits(a->rotation),Bits(b->rotation));
    }
};
// Also use the runtime dispatcher, which must resolve the indicator
// layers from the containing scene, even with the same IDs in another.
void Binding() {
    Memory io;
    io.data=Data{0}.Make();
    SceneDisplay display;
    SceneRuntime runtime(io,display);
    auto* other=runtime.stack.Load("second","dummy");
    auto* scene=runtime.stack.Load("first","dummy");
    Check(other && scene);
    auto* group=scene->Find(root);
    auto* child=scene->Find(4u);
    auto* needle=scene->Find(arrow);
    Check(group && child && needle && group->style.widget.GetRadial());
    auto& wheel=group->style.widget.Radial();
    Check(wheel.selected==-1);
    group->events[12].push_back({"analog",""});
    for (int key:{5,21,22,23}) child->events[key].push_back({"child",""});
    std::vector<int> events;
    runtime.ticks.clock=[] { return 1.; };
    runtime.ticks.actions=[&](Element& e,const MauiEvent& event,const char*,const char*) {
        Check(&e==(event.type==12?group:child));
        events.push_back(event.type);
        return true;
    };
    MauiEvent v;
    v.type=MET_JoystickAnalogMotion;
    v.axis=EMJA_LeftThumbstick;
    v.joystickX=v.sampleX=32767;
    Check(runtime.ticks.Dispatch(*group,v));
    Check(wheel.selected==4 && needle->visible && !needle->rotation);
    Check(other->Find(arrow)->rotation!=0);
    v.type=MET_JoystickButtonPress;
    v.button=EMJB_A;
    Check(runtime.ticks.Dispatch(*group,v));
    v.type=MET_JoystickButtonRelease;
    Check(runtime.ticks.Dispatch(*group,v));
    v.type=MET_JoystickAnalogMotion;
    v.joystickX=v.sampleX=0;
    wheel.retain=false;
    Check(runtime.ticks.Dispatch(*group,v));
    Check(!needle->visible && !scene->Find(hand)->visible && wheel.selected==-1);
    Check(events==std::vector<int>{21,12,5,22,23,12});
}
} // namespace sceneradial
int main(int argc,char** argv) {
    sceneradial::Binding();
    return sceneradial::Run<sceneradial::Native>(argc,argv);
}
