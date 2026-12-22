#include "../src/moho/UISceneTicks.h"
#include "../src/moho/UISceneStack.h"
#include "../src/moho/Joystick.h"
#include "../src/moho/Console.h"
#include "sceneticks_fixture.h"
#include <stdexcept>
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "scenestack_fixture.h"

namespace sceneticks {
using namespace Moho;
using namespace Moho::ui;
SceneTicks* ticks;
inline void Change(U i,bool add) {
    if (add) ticks->Register(hooks[i]);
    else ticks->Unregister(hooks[i]);
}
void ProbeContainers() {
    SceneDisplay::Callbacks<float> list;
    for (U i=0;i<count;i+=2) {
        list.Add(hooks[i]);
        Check(list.active.insert(hooks[i]).second);
    }
    Check(list.active.size()==list.additions.size());
    Check(*list.active.begin()==hooks[0] && *list.active.rbegin()==hooks[count-1]);
    auto node=list.additions.begin();
    for (U i=0;i<count;++i) {
        auto range=list.active.equal_range(hooks[i]);
        Check(range.first==list.active.lower_bound(hooks[i]));
        if (i%2==0) {
            Check(range.first!=list.active.end() && *range.first==hooks[i]);
            Check(*node++==hooks[i]);
        }
        std::printf(" %d.%d",int(range.first==range.second),int(range.second==list.active.end()));
    }
    Check(node==list.additions.end());
    list.active.clear();
    Check(list.active.empty());
    std::puts("");
}
struct Native {
    SceneTicks scene;
    scenestack::Memory io;
    SceneStackHost host{io};
    SceneStack stack{host};
    Scene* loaded=nullptr;
    Element controls[3];
    double now=0;
    Native() {
        auto& registry=Console::Get();
        auto* var=registry.Find("joy_uiAnalogRepeatRate");
        Check(var);
        std::printf("%s [%s] %08x\n",var->Name(),var->Help(),Bits(scene.analogRepeatRate));
        registry.Execute("joy_uiAnalogRepeatRate -0.25");
        std::printf("configure %08x\n",Bits(scene.analogRepeatRate));
        ProbeContainers();
        scene.analogRepeatRate=.3f;
        host.update=[](Element&,float elapsed){ Update(elapsed); };
        io.data=uiscene::Generate(0);
        Check(stack.Load("empty","file"));
        io.data=scenestack::Case{0}.Make();
        loaded=stack.Load("panel","file");
        Check(loaded);
        ticks=&scene;
        controls[0].parent=controls+1;
        controls[1].parent=controls+2;
        scene.clock=[this]{ return now; };
        scene.handle=[this](Element& item,const MauiEvent& e) {
            Check(e.button==EMJB_None && !e.wheelDelta && !e.wheelRotation && !e.modifiers &&
                  !e.keyCode && !e.rawKeyCode && !e.trigger);
            return Handle(U(&item-controls),e.type,e.axis,e.joystickX,e.joystickY,
                          e.sampleX,e.sampleY,Bits(e.x),Bits(e.y));
        };
    }
    void Status() {
        Show(Bits(scene.rate),Bits(scene.deadline),scene.Ready(),scene.Navigating(),
             scene.LeftBlocked(),scene.RightBlocked());
    }
    void Frame(Sample s) {
        now=s.Time()/1024.;
        auto state=s.Data();
        auto& joystick=Joystick::Get();
        joystick.SetLiveState(state);
        Check(!std::memcmp(&joystick.LastLiveState(),&state,sizeof(state)));
        scene.focus=s.Focus()?controls:nullptr;
        loaded->active=s.Active();
        scene.enabled=s.Enabled();
        scene.leftBlocked=s.Left();
        scene.rightBlocked=s.Right();
        scene.navigation=s.Navigation();
        scene.analogRepeatRate=Number(s.Rate());
        if (s.i%4==1) scene.ResetRate();
        scene.deadline=Number(s.Deadline());
        scene.Update(Number(s.Elapsed()),&stack);
        Status();

        MauiEvent event;
        event.type=EMauiEventType(s.Type());
        event.axis=EMauiJoystickAxis(s.Axis());
        event.joystickX=state.left.x;
        event.joystickY=state.left.y;
        event.sampleX=state.rawLeft.x;
        event.sampleY=state.rawLeft.y;
        std::printf(" D%d",scene.Dispatch(*controls,event));
        Status();
        Element* target=s.i%4==3?nullptr:controls+s.i%4;
        scene.SetFocus(target);
        Check(scene.focus==target);
        scene.focus=nullptr;
        if (s.i%12==3) {
            scene.Delay();
            Status();
        }
    }
    ~Native() {
        ticks=nullptr;
        Joystick::Get().SetLiveState({});
        SceneTicks::analogRepeatRate=.3f;
    }
};
} // namespace sceneticks
int main(int argc,char** argv) {
    int result=sceneticks::Run<sceneticks::Native>(argc,argv);
    using namespace Moho::ui;
    try { SceneDisplay::CheckPending(0x3fffffffu);std::abort(); }
    catch (const std::length_error& e) { std::puts(e.what()); }
    try { SceneDisplay::CheckActive(0x3ffffffeu);std::abort(); }
    catch (const std::length_error& e) { std::puts(e.what()); }
    return result;
}