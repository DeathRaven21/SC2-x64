#include "camnis_fixture.h"
#include "../src/moho/CameraList.h"
#include "../src/moho/CameraLua.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace camnis {
using namespace Moho;
struct Native {
    ScriptState state;
    CameraList cameras;
    CameraImpl camera{256,256};
    STIMap map{256,256};
    Native() {
        auto* L=state.Get();
        Check(!camera.IsNISMode());
        RegisterCameraLookup(L,cameras);
        Run("current={}");
        lua_getglobal(L,"current");
        Check(camera.Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        cameras.Add(camera);
        camera.lockFocus=camera.lockFov=true;
        camera.SetViewport({0,0},{800,600});
        camera.SetAngles(.75f,.25f);
    }
    void Run(const std::string& code) {
        Check(!state.Run(code,"@fixture") && !lua_gettop(state.Get()));
    }
    void Test(float range,float fov) {
        camera.distance=range;
        camera.SetFov(fov);
        Print(U(camera.IsNISMode()));
        camera.RefreshView();
        Print(camera.View().matrices.projection);
        cameras.Advance(map,.5f,.125f);
        Print(camera.View().matrices.projection);
    }
};
} // namespace camnis
int main(int argc,char** argv) { return camnis::Cases<camnis::Native>(argc,argv); }