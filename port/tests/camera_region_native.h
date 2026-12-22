#pragma once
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
    UserEntityMap entities;
    CameraList list;
    CameraImpl* c=nullptr;
    explicit Native(bool tracking=false) {
        Fill(heights);
        RegisterCameraMethods(state.Get(),list,tracking?&entities:nullptr);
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
