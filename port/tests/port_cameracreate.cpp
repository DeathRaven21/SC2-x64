#include "cameracreate_fixture.h"
#include "../src/moho/CameraList.h"
#include "../src/moho/CameraLua.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace camcreate {
using namespace Moho;
struct Observer : Listener<const CameraTrackingEvent&> {
    void OnEvent(const CameraTrackingEvent&) override { Check(false); }
};
struct Native {
    ScriptState state;
    HeightMap heights{256,256};
    STIMap map{heights};
    CameraList cameras;
    CameraImpl* objects[7]{};
    Observer links[7];
    int baseline;
    Native() {
        RegisterCameraLookup(state.Get(),cameras);
        Check(!lua_gettop(state.Get()));
        baseline=CScriptEvent::InstanceCount();
    }
    void Script(const std::string& s) { Check(!state.Run(s,"@fixture")); }
    void Create(U j,const char* name,bool script,int tick) {
        auto& c=cameras.Create(name,map,script?state.Get():nullptr,
                               [tick]{ return GameTimeSource::Frame{tick,.125f}; });
        objects[j]=&c;
        Check(cameras.Cameras().size()==j+1 && cameras.Find(name)==&c);
        Check(c.tracking.terrain==&map && c.tracking.subjects.empty() && c.tracking.bone==-1);
        Check(c.clocks[0] && c.clocks[1]);
        if (script) Check(CScriptEvent::Find(c.Table())==&c);
        else Check(!c.Table().State());
        c.tracking.changes.Subscribe(links[j]);
        std::printf("%s ",c.Name());
        for (bool v:{bool(c.mSet),c.orthographic,c.Rotated(),c.reticleDrift,c.tracking.customTangents,
                    c.destroyed,c.lockFocus,c.lockFov}) Print(U(v));
        for (float v:{c.Fov(),c.Pitch(),c.targetPitch,c.Yaw(),c.targetYaw,c.Distance(),
                      c.TargetDistance(),c.lastWheel}) Print(v);
        Print(c.mode);
        for (auto point:{c.goal,c.Focus()}) { Print(point.x);Print(point.y);Print(point.z); }
        Print(c.gameClock);Print(c.shake.Sign());Print(c.strength);
        Print(c.View().origin);Print(c.View().size);
        Print(float(c.clocks[1]->Time()));
        auto& s=cameras.Defaults().settings;
        for (float v:{s.nearZoom,s.farZoom,s.farFov,s.farPitch,s.extraWidth}) Print(v);
        Print(U(lua_gettop(state.Get())));
    }
    void Reset(U count) {
        cameras.ResetWorld(map);
        for (U i=0;i<count;++i) {
            auto& c=*objects[i];
            Print(c.Fov()); Print(c.Pitch()); Print(c.Yaw()); Print(c.Distance());
        }
    }
    void Destroy(U j,U route) {
        auto* c=objects[j];
        if (route==0) delete c;
        else if (route==1) delete static_cast<CScriptEvent*>(c);
        else if (route==2) delete static_cast<CScriptObject*>(c);
        else cameras.Remove(*c);
        Check(!links[j].Subscribed());
    }
    void Finish(U count) {
        std::vector<std::unique_ptr<CameraImpl>> skipped;
        cameras.Shutdown(&skipped);
        Check(cameras.Cameras().empty());
        for (U j=0;j<count;++j) Print(U(!links[j].Subscribed()));
        skipped.clear();
        for (U j=0;j<count;++j) Check(!links[j].Subscribed());
        Check(CScriptEvent::InstanceCount()==baseline);
        cameras.Advance(map,.375f,.125f);
        Script("assert(not GetCamera('WorldCamera') and not GetCamera('MiniMap'))");
        Print(U(lua_gettop(state.Get())));
    }
};
} // namespace camcreate
int main(int argc,char** argv) { return camcreate::Cases<camcreate::Native>(argc,argv); }