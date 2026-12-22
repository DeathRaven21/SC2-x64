#include "mauicontrol_native.h"
#include "viewframe_fixture.h"
#include "../src/moho/WorldViewFrame.h"

namespace mauitest {
using namespace Moho;
struct Native : maui64::State {
    const FramePlan* plan=nullptr;
    std::unique_ptr<CMauiControl> view;
    WorldPointer pointer;
    WorldStickState axes;
    WorldController controller;
    WorldMouseState mouse;
    bool pending=false;
    WorldViewPad pad{axes,controller,pending};
    MauiKeyInput keys;
    int hover=0;
    WorldViewFrame frame{pointer,mouse,pad};

    Native() {
        Run(frameScript);
        view=std::make_unique<CMauiControl>(Global("widget"));
        keys.windows.push_back({1,2});keys.foreground=1;
        keys.keyState=[this](int key){ return plan->Key(KeycodeMSWToMaui(key))?-1:0; };
        frame.keys=&keys;
        frame.refreshHover=[](){ std::printf(" H"); };
        frame.worldFocused=[this](){ return hover!=2; };
        frame.updateCursor=[](){ std::printf(" U"); };
        frame.scrollBounds=[this](gpg::Rect2i& rect){
            std::printf(" W");
            rect={plan->l,plan->t,plan->l+plan->w,plan->t+plan->h};
            return plan->edge;
        };
        pointer.read=[this](){ std::printf(" P");return WorldPointer::Point{plan->px,plan->py}; };
        pointer.move=[](WorldPointer::Point p){ std::printf(" m%d,%d",p.x,p.y); };
    }
    void Orbit(float x,float y) { TraceCamera('o',x,y); }
    void Adjust(float value) { std::printf(" a%x",Bits(value)); }
    void Translate(float x,float y) { TraceCamera('t',x,y); }
    void Scroll(draw::Point2 p,bool key) { TraceCamera(key?'s':'p',p.x,p.y); }
    void Reset() { std::printf(" R"); }
    float Distance() const { std::printf(" D");return 512; }
    const char* Name() const { std::printf(" N");return "Aux"; }
    float MapDistance() const { std::abort(); }
    void SetTargetDistance(float) { std::abort(); }
    void SetZoomScale(float) { std::abort(); }
    void GetViewport(draw::Point2&,draw::Point2&) const { std::abort(); }
    void SetPointer(float,float) { std::abort(); }

    void Begin(const FramePlan& p) {
        plan=&p;
        Run("result='' elapsed=0");
        frame.keyboard=p.keyboard;frame.controller=p.controller;
        mouse.inside=p.inside;mouse.turning=p.turning;mouse.alternate=p.alternate;
        frame.blockPan=p.blockPan;pad.cursorBlocked=p.blockCursor;
        frame.primary=p.primary;frame.secondary=p.secondary;
        pointer.active=p.captured;frame.iconsVisible=p.icons;
        draw::defaultIndicators.freeCamera=p.freeCamera;WorldViewSettings::autoResetPivot=p.reset;
        frame.focus.active=p.active;frame.focus.refresh=p.refresh;
        WorldViewSettings::screenEdgeScrollView=p.allowEdge;
        WorldViewSettings::arrowKeysScrollView=p.allowArrows;
        frame.direction={p.sx,p.sy};
        WorldViewSettings::keyboardPanSpeed=p.pan;WorldViewSettings::keyboardPanMultiplier=p.panScale;
        WorldViewSettings::keyboardRotateSpeed=p.rotate;WorldViewSettings::keyboardRotateMultiplier=p.rotateScale;
        pointer.delta={};pointer.center={11,13};pointer.saved={16,90};
        axes.leftX=-2900;axes.leftY=7211;
    }
    void Tick(const FramePlan&,int h,float dt) {
        hover=h;
        auto* L=vm.Get();
        const int top=lua_gettop(L);
        frame.Advance(*view,*this,dt);
        Check(lua_gettop(L)==top);
        lua_getglobal(L,"elapsed");
        U elapsed=Bits(float(lua_tonumber(L,-1)));
        lua_pop(L,1);
        TraceFrame(frame.focus.active,frame.focus.refresh,mouse.turning,frame.iconsVisible,
                   pointer.active,pointer.delta.x,pointer.delta.y,
                   Bits(frame.direction.x),Bits(frame.direction.y),elapsed,Result());
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    Moho::CMauiControl::RegisterReflection();
    return mauitest::FrameCases<mauitest::Native>(argc,argv);
}
