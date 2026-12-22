#include "camregion_fixture.h"
#include "../src/moho/CameraList.h"
#include "../src/moho/CameraLua.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace camregion {
using namespace Moho;
struct Native {
    ScriptState state;
    HeightMap heights{width,height};
    STIMap map{heights};
    CameraList list;
    CameraImpl* c=nullptr;
    Native() {
        // The fifth level here is five cells wide. The next stored
        // grid has two columns even when the dirty region rounds to three.
        HeightMap uneven(160,128);
        for (int z=0;z<uneven.Height();++z)
            for (int x=0;x<uneven.Width();++x)
                uneven.Data()[z*uneven.Width()+x]=std::uint16_t(1+x+z);
        uneven.UpdateRanges({0,0,160,128});
        Check(uneven.GetLevel(5).width==5 && uneven.GetLevel(6).width==2);
        Check(uneven.Range(4,3,5).high==289 && uneven.Range(1,1,6).high==257);
        Check(uneven.Range(0,0,8).low==1 && uneven.Range(0,0,8).high==257);
        Fill(heights);
        RegisterCameraMethods(state.Get(),list);
        Check(!lua_gettop(state.Get()));
    }
    void Script(const std::string& s) {
        if (state.Run(s,"@region")) {
            std::fprintf(stderr,"%s\n",lua_tostring(state.Get(),-1));
            Check(false);
        }
        Check(!lua_gettop(state.Get()));
    }
    void Start(int i) {
        Script(module);
        c=&list.Create("WorldCamera",map,state.Get(),
                       [i]{return GameTimeSource::Frame{17+i,.375f};});
        c->controller=i%2==1;
    }
    void Record() {
        for (float v:{c->Fov(),c->tracking.targetFov,c->Pitch(),c->targetPitch,c->Yaw(),c->targetYaw,
                      c->Distance(),c->TargetDistance(),c->lastWheel}) Print(v);
        Print(c->mode);Print(c->gameClock);
        Print(c->Focus());Print(c->Target());Print(c->tracking.box);
        auto& t=c->tracking;
        Print(t.start.focus);
        for (float v:{t.start.distance,t.duration,t.rotationDuration,t.startTime,t.start.pitch,t.start.yaw,t.start.fov})
            Print(v);
        for (bool flag:{c->mSet,c->Rotated(),t.customTangents,c->lockFocus,c->lockFov}) Print(U(flag));
        const auto& s=c->settings;
        for (float v:{s.nearZoom,s.farZoom,s.nearFov,s.farFov,s.nearPitch,s.farPitch,s.extraWidth,
                      s.controllerNearZoom}) Print(v);
    }
    void Finish() {
        list.Remove(*c);
        c=nullptr;
        Script("assert(not GetCamera('WorldCamera')) c=nil");
    }
};
} // namespace camregion
int main(int argc,char** argv) { return camregion::Run<camregion::Native>(argc,argv); }
