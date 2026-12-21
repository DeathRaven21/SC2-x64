#include "worldmotion_fixture.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UserWorldInput.h"
extern "C" {
#include <lua.h>
}

namespace worldmotion {
using namespace Moho;
struct Widget final : CScriptObject {
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
};
struct Camera : WorldCamera {
    float distance=0;
    float Distance() const override { return distance; }
    void Orbit(float x,float y) override { ShowPair('O',x,y); }
    void Adjust(float steps) override { ShowValue('A',steps); }
    void Pan(float x,float y) override { ShowPair('P',x,y); }
    void Reset() override { std::printf(" R"); }
    void SetPointer(float x,float y) override { ShowPair('S',x,y); }
    void Zoom(float steps) override { ShowValue('Z',steps); }
    void SetStickStrength(float value) override { ShowValue('G',value); }
    void CapturePointer(bool) override { Check(false); }
};
void Test(U n) {
    MAUI_RegisterEventTypes();
    ScriptState ui;
    auto* L=ui.Get();
    Check(!ui.Run(script,"@motion"));
    Widget widget;
    lua_getglobal(L,"world");
    Check(widget.Attach(LuaObject(L,-1)));
    lua_settop(L,0);
    CClientManagerImpl manager(0,0,false);
    CMarshaller send{manager};
    CSimDriver driver(send);
    UserCommandDB db(0);
    SimConsoleContext view;
    view.lua=L;
    UserOrderContext orders(driver,db,view);
    UserWorldView world(orders);
    UserUnit focus;
    WorldOrderServices services;
    for (U i=0;i<n;++i) {
        Sample p(i);
        Camera camera;
        camera.distance=p.distance;
        UserWorldInput in(world,services,widget);
        services.controller=p.controller;
        in.cameraMode=p.cameraMode;
        in.camera=&camera;
        auto& m=in.mouse;
        m.absolute=true;m.inside=p.inside;m.turning=p.turning;m.space=p.space;m.slow=p.slow;
        m.alternate=p.alternate;m.blocked=p.blocked;m.rotateAllowed=p.rotateAllowed;
        m.allowFar=p.allowFar;m.resetOnExit=p.reset;
        m.previousX=17;m.previousY=-7;m.deltaX=27;m.deltaY=-18;
        auto& s=in.stick;
        s.focus.Set(&focus);
        s.waitLeft=p.waitLeft;s.waitRight=p.waitRight;s.invertX=p.invert;
        s.proportional=p.proportional;s.rotate=p.rotate;s.allowRotate=p.allowRotate;
        s.leftTrigger=p.leftTrigger;s.rightTrigger=p.rightTrigger;s.armed=p.rightTrigger;
        s.leftX=54;s.leftY=32;s.turnX=17;s.turnY=-42;s.zoom=55;
        in.leftTrigger=[](bool down) { std::printf(" L");Show(down); };
        in.startTimer=[](auto which,int ms) {
            Check(which==UserWorldInput::Timer::Trigger);
            std::printf(" T");Show(ms);Show(1);
        };
        WorldCursor point;
        point.valid=true;point.feedback={27,19,0};
        MauiEvent e;
        e.type=EMauiEventType(p.type);e.axis=EMauiJoystickAxis(p.axis);
        e.joystickX=p.x;e.joystickY=p.y;e.sampleX=p.a;e.sampleY=p.b;
        e.wheelRotation=p.rotation;e.wheelDelta=120;e.modifiers=p.modifiers;
        e.control.Set(&widget);
        Check(!ui.Run("result=''","@motion"));
        std::printf("%u",i);Show(in.Handle(e,point));
        Show(m.inside);Show(m.turning);Show(m.rotated);
        Show(Bits(m.previousX));Show(Bits(m.previousY));Show(m.deltaX);Show(m.deltaY);
        Show(s.waitLeft);Show(s.waitRight);Show(s.leftMoving);Show(s.small);Show(s.large);
        Show(s.focus.Get()!=nullptr);Show(s.leftX);Show(s.leftY);Show(s.rightY);
        Show(s.turnX);Show(s.turnY);Show(s.zoom);Show(s.leftTrigger);Show(s.rightTrigger);Show(s.armed);
        Check(!lua_gettop(L));
        lua_getglobal(L,"result");std::printf(" %s\n",lua_tostring(L,-1));lua_pop(L,1);
    }
    // A desktop host can supply relative deltas. No Windows input or cursor calls here.
    struct RelativeCamera final : Camera {
        int acquired=0,released=0,moves=0;
        void CapturePointer(bool enable) override { if (enable) ++acquired;else ++released; }
        void Pan(float x,float y) override {
            if (!moves) Check(x==0 && y==0);
            else Check(x==2 && y==-4);
            ++moves;
        }
    } relative;
    UserWorldInput in(world,services,widget);
    in.camera=&relative;in.mouse.alternate=true;in.mouse.space=true;
    in.mouse.deltaX=1;in.mouse.deltaY=-7;
    WorldCursor point;
    MauiEvent event;
    Check(in.Handle(event,point));
    Check(in.mouse.captured && relative.acquired==1 && relative.moves==1);
    in.mouse.deltaX=8;in.mouse.deltaY=-16;
    Check(in.Handle(event,point));
    Check(relative.moves==2 && relative.acquired==1 && !in.mouse.deltaX && !in.mouse.deltaY);
    in.mouse.space=false;
    Check(in.Handle(event,point) && !in.mouse.captured && relative.released==1);
    bool panning=false;
    in.capture=[&](auto gesture,const auto& source,const auto& order) {
        Check(gesture==UserWorldInput::Gesture::Pan && source.keyCode==2);
        Check(order.kind==WorldOrderEvent::None && order.modifiers==4);
        panning=true;
    };
    event.type=MET_ButtonPress;event.keyCode=2;event.modifiers=4;
    Check(!in.Handle(event,point) && panning);
}
} // namespace worldmotion

int main(int argc,char** argv) {
    worldmotion::Test(argc>1?std::atoi(argv[1]):4096);
}
