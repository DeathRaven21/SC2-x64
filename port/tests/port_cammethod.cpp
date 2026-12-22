#include "../src/moho/CameraImpl.h"
#include "../src/moho/CameraList.h"
#include "../src/moho/CameraLua.h"
#include "../src/moho/LuaFactory.h"
#include "../src/moho/ScriptState.h"
#include "cammethod_fixture.h"
extern "C" {
#include <lua.h>
}

namespace cammethods {
using namespace Moho;
struct Native {
    ScriptState vm;
    CameraList list;
    CameraImpl c{256,256};
    explicit Native(const Trial& t) {
        auto* L=vm.Get();
        RegisterCameraMethods(L,list);
        Check(!lua_gettop(L));
        Run("assert(GetCameraPositionAndZoom==nil and GetCameraRotationAngle==nil) current={}");
        RegisterCameraSimQueries(L,list);
        lua_getglobal(L,"current");
        Check(c.Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        Check(CameraLuaFactory().Get(L).Push());
        lua_setglobal(L,"methods");
        list.Add(c);
        c.controller=t.Controller();
        c.settings.spinPitch=t.SpinPitch();
        c.SetViewport({4,6},{t.Width(),480});
        c.SetFov(t.Lens());c.tracking.targetFov=t.Lens();
        c.SetAngles(t.Yaw(),t.Pitch());
        c.distance=t.Distance();c.SetTargetDistance(90);
        c.tracking.clock=[time=t.Time()] { return time; };
        c.tracking.complete.Set(true);
        Run("CameraSetMinNearClipNIS(methods.GetMinZoom())");
        Check(CameraMinNearClipNIS==(t.Controller()?36:18));
        CameraMinNearClipNIS=2.5f;
    }
    void Run(const std::string& source) {
        auto* L=vm.Get();
        if (vm.Run(source,"@fixture")) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
            Check(false);
        }
        Check(!lua_gettop(L));
    }
    void Record() {
        auto* L=vm.Get();
        for (auto* name:results) {
            lua_getglobal(L,name);
            Check(lua_type(L,-1)==LUA_TNUMBER);
            Print(float(lua_tonumber(L,-1)));
            lua_pop(L,1);
        }
        for (float v:{c.Fov(),c.tracking.targetFov,c.Pitch(),c.targetPitch,c.Yaw(),c.targetYaw,
                      c.distance,c.TargetDistance(),c.lastWheel,c.tracking.turnsPerSecond,
                      c.tracking.distancePerSecond,CameraMinNearClipNIS}) Print(v);
        Print(c.Focus());Print(c.Target());
        for (int v:{c.mode,c.gameClock,c.tracking.easing}) Print(v);
        for (bool v:{c.Rotated(),c.resetting,c.joyStickDead,c.reticleDrift,c.tracking.customTangents,
                     c.lockFocus,c.lockFov,c.mSet}) Print(int(v));
        Print(c.tracking.start.focus);
        for (float v:{c.tracking.start.distance,c.tracking.start.pitch,c.tracking.start.yaw,c.tracking.start.fov,
                      c.tracking.duration,c.tracking.rotationDuration,c.tracking.startTime}) Print(v);
        std::puts("");
    }
    void Projection() {
        c.controller=false;
        for (bool cinematic:{true,false}) {
            c.RefreshView(cinematic);
            Print(c.View().matrices.projection);
        }
    }
    void Remove() { list.Remove(c); }
};
} // namespace cammethods

int main(int argc,char** argv) { return cammethods::Cases<cammethods::Native>(argc,argv); }
