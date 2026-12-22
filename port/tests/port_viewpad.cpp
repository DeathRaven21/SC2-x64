#include "viewpad_fixture.h"
#include "../src/moho/WorldViewPad.h"
#include "../src/moho/CameraImpl.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/LuaObject.h"
extern "C" {
#include <lua.h>
}

namespace mauitest {
using namespace Moho;
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    const PadPlan* plan=nullptr;
    UserEntity unit;
    SimConsoleContext session;
    UserEntity* current=nullptr;
    WorldStickState axes;
    WorldController control;
    bool pending=false;
    WorldViewPad pad{axes,control,pending};

    UserEntity* TrackedEntity() const { std::printf(" T");return current; }
    void StopTracking() { std::printf(" S"); }
    void FocusSelection(const UserSelection& selection,bool track,float range,float seconds) {
        Check(selection.size()==1 && selection.begin()->second.Get()==&unit && track && Bits(seconds)==0);
        Output("f",range);
    }
    float Distance() const { std::printf(" D");return plan->distance; }
    float MapDistance() const { std::printf(" M");return plan->map; }
    void SetTargetDistance(float v) { Output("t",v); }
    void SetZoomScale(float v) { Output("s",v); }
    void Scroll(draw::Point2 p,bool keyboard) { Check(!keyboard);Output("p",p.x,p.y); }
    void Orbit(float x,float y) { Output("o",x,y); }
    void Reset() { std::printf(" R"); }
    void SetPointer(float x,float y) { Output("c",x,y); }
    void GetViewport(draw::Point2& origin,draw::Point2& size) const {
        float a[2],b[2];
        std::printf(" V");plan->View(a,b);
        origin={a[0],a[1]};size={b[0],b[1]};
    }
    const char* Name() const { std::printf(" N");return plan->Name(); }
    void Run(const char* code) { Check(!vm.Run(code,"@pad")); }
    Native() {
        CameraImpl camera(512,512);
        camera.SetViewport({10,12},{320,200});
        Run("function import(path) return {ZoomIn=function() error('zoom') end,"
            "ZoomOut=function() error('zoom') end,JoyStickDead=function(b) dead=b end} end");
        int top=lua_gettop(L);
        axes.zoom=8192;
        pad.Zoom(camera,.25f,L);
        Check(camera.pointer.x==170 && camera.pointer.y==112);
        axes.zoom=-8192;
        pad.Zoom(camera,.25f,L);
        Run("assert(dead==false)");
        axes.zoom=0;
        pad.Zoom(camera,.25f,L);
        Run("assert(dead==true)");
        Check(lua_gettop(L)==top);
        session.selected.try_emplace(0,nullptr);
        pad.ToggleTracking(camera,session);
        Check(session.selected.empty());
        Run(padScript);
        pad.restart=[this](WorldViewPad::Timer timer,int ms) {
            Check(timer==WorldViewPad::CameraReset && ms==500);
            std::printf(" A");
            if (plan->Clear()) axes.turnX=axes.turnY=axes.zoom=0;
        };
    }
    void Begin(const PadPlan& p) {
        plan=&p;
        Run("clear()");
        control.firstBlock=p.first;control.secondBlock=p.second;control.thirdBlock=p.third;
        control.secondActive=p.secondOn;control.thirdActive=p.thirdOn;
        pad.allowFocusChange=p.focus;pad.disabled=p.disable;
        pending=p.pending;pad.cursorBlocked=p.blocked;
        WorldViewSettings::enableCameraSnapBack=p.snapBack;pad.stickZoom=p.sticky;
        WorldViewSettings::invertRightYAxis=p.invert;axes.armed=p.armed;axes.rightTrigger=p.trigger;
        WorldViewSettings::stickZoomMin=p.lo;WorldViewSettings::stickZoomSet=p.set;
        WorldViewSettings::stickZoomMax=p.hi;StrategicSettings::zoomLowerBound=p.threshold;
        WorldViewSettings::cameraRotateRate=p.rate;WorldViewSettings::cameraZoomRate=p.zoomRate;
        pad.stickyScale=p.scale;pad.zoomState=p.state;pad.held=0;
        axes.leftX=p.x;axes.leftY=p.y;axes.rightY=p.ry;
        axes.turnX=p.tx;axes.turnY=p.ty;axes.zoom=p.zoom;
    }
    void Track(U kind) {
        session.selected.clear();
        if (kind) session.selected.try_emplace(0,&unit);
        current=kind==2?&unit:nullptr;
        pad.ToggleTracking(*this,session);
    }
    void Pan(float dt) { pad.Pan(*this,dt); }
    void Rotate(float dt) { pad.Rotate(*this,dt); }
    void Timer(U id) { pad.Timeout(*this,id); }
    bool Snap(Short axis) { return pad.Snap(*this,axis); }
    void Zoom(float dt) {
        int base=lua_gettop(L);
        pad.Zoom(*this,dt,L);
        Check(lua_gettop(L)==base);
        lua_getglobal(L,"result");
        std::printf(" %s",lua_tostring(L,-1));
        lua_pop(L,1);
        for (auto key:{"amount","pressure"}) {
            lua_getglobal(L,key);
            Check(lua_type(L,-1)==LUA_TNUMBER);
            std::printf(":%x",Bits(float(lua_tonumber(L,-1))));
            lua_pop(L,1);
        }
    }
    void Show() {
        ShowPad(axes.leftX,axes.leftY,axes.turnX,axes.turnY,axes.zoom,axes.rightY,
                pending,axes.armed,pad.held,pad.zoomState);
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::PadCases<mauitest::Native>(argc,argv); }
