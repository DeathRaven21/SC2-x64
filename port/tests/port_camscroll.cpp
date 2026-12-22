#include "camscroll_fixture.h"
#include "../src/moho/CameraImpl.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}
namespace camscroll {
inline int x,y;
inline void Move(int a,int b) { x=a;y=b; }
using namespace Moho;
struct Native {
    ScriptState state;
    CameraImpl c{256,256};
    WorldCursor cursor;
    Native() {
        auto* L=state.Get();
        Check(!state.Run("function import() return {IsNISMode=function() return nis end} end","@fixture"));
        lua_newtable(L);
        Check(c.Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        cursor.feedback={-103.625f,79.999f,0};
    }
    void Test(const Trial& t) {
        Check(!state.Run(t.NIS()?"nis=true":"nis=false","@fixture"));
        x=y=-1;
        c.input.cursor=t.Session()?&cursor:nullptr;
        c.input.movePointer=t.Feedback()?Move:nullptr;
        c.controller=t.Controller();
        c.playable={12,10,228,220};
        c.defeated=!t.Session();
        c.controls.panSpeed=t.pan;c.controls.keyPanSpeed=t.key;c.controls.joyPanSpeed=t.joy;
        c.controls.joyNearPan=t.rates[0];c.controls.joyMidPan=t.rates[1];c.controls.joyFarPan=t.rates[2];
        c.SetViewport({0,0},{t.width,t.height});
        std::memcpy(c.View().inverseView.row[0],&t.side,12);
        std::memcpy(c.View().inverseView.row[1],&t.forward,12);
        c.distance=t.distance;
        c.mode=int(t.n%5);
        c.tracking.delay=.25f;
        c.tracking.waiting=true;
        c.pad.scrolled=c.destroyed=false;
        c.goal=t.goal;
        c.SetStickStrength(t.strength);
        c.SetZoomScale(t.scale);
        c.SetMouseMode(t.MouseMode());
        Print(U(c.MouseMode()));
        Print(c.pad.zoomScale);
        Print(U(c.IsDestroyed()));
        c.MarkDestroyed();
        Print(U(c.IsDestroyed()));
        c.Scroll({t.x,t.y},t.Keyboard());
        Print(c.goal.x);Print(c.goal.y);Print(c.goal.z);Print(c.mode);Print(c.tracking.delay);
        Print(U(c.tracking.waiting));Print(U(c.pad.scrolled));
        Print(x);Print(y);
        Check(!lua_gettop(state.Get()));
    }
};
} // namespace camscroll
int main(int argc,char** argv) { return camscroll::Cases<camscroll::Native>(argc,argv); }