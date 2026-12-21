#include "../src/moho/CameraDefaults.h"
#include "../src/moho/CameraList.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}
#include "cameradefaults_fixture.h"

namespace camdefaults {
using namespace Moho;
struct Native {
    HeightMap heights{256,256};
    STIMap map{heights};
    CameraImpl cameras[3]{CameraImpl(256,256),CameraImpl(256,256),CameraImpl(256,256)};
    CameraDefaults current;
    ScriptState vm;
    Native() {
        for (int i=0;i<3;++i) {
            auto& c=cameras[i];
            c.tracking.name=i==1 ? "MiniMap" : "WorldCamera";
            c.SetExpanded(i!=1);
            c.SetViewport({0,0},{float(800+64*i),600});
        }
        All(3);
    }
    void ScriptText(const std::string& script) {
        if (vm.Run(script,"@defaults")) std::abort();
    }
    void Load(int mode) {
        CameraList list;
        if (mode!=2) list.Add(cameras[0]);
        list.Add(cameras[1]);
        if (mode!=2) list.Add(cameras[2]);
        if (mode==0)
            current.Load(vm.Get(),cameras[1],"/lua/system/CameraDefaults.lua","CurrentCameraDefaults",&list);
        else current.ResetWorldCamera(vm.Get(),list,map);
    }
    void All(int count) {
        CameraList list;
        for (int i=0;i<count;++i) list.Add(cameras[i]);
        list.ResetWorld(map);
    }
    void Verify() {
        if (lua_gettop(vm.Get())) std::abort();
        lua_getglobal(vm.Get(),"n");
        Print(U(lua_tonumber(vm.Get(),-1)));
        lua_pop(vm.Get(),1);
    }
    void Report() const {
        auto& s=current.settings;
        for (float v:{s.nearZoom,s.farZoom,s.nearFov,s.farFov,s.nearPitch,s.farPitch,
                      s.zoomAmount,s.minimumRate,s.zoomRate,s.spinSpeed,current.panSpeed,
                      current.keyPanSpeed,current.joyPanSpeed,s.minPitch,s.extraWidth,
                      current.joyZoomSpeed,current.joyNearPan,current.joyMidPan,current.joyFarPan,
                      current.joyDetach,current.joyAcceleration,s.controllerNearZoom}) Print(v);
        Print(U(s.spinPitch));Print(U(s.zoomToCursor));Print(U(current.fixedDistance));
        for (const auto& c:cameras) {
            Print(c.Yaw());Print(c.targetYaw);Print(c.Pitch());Print(c.Fov());Print(c.Distance());
        }
    }
};
} // namespace camdefaults

int main(int argc,char** argv) {
    camdefaults::Native run;
    return camdefaults::Cases(argc,argv,run);
}