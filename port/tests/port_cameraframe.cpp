#include "../src/moho/CameraImpl.h"
#include "../src/moho/IndicatorConsole.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/STIMap.h"
#include "cameraframe_fixture.h"

namespace camframe {
using namespace Moho;
void Check(const Trial& t,const HeightMap& terrain) {
    STIMap map(terrain);
    map.SetWater(t.wet,1.25f);
    CameraImpl c(128,128);
    auto& eye=c.View();
    c.playable={12,10,116,106};
    c.defeated=t.defeated;
    c.settings.farZoom=t.farZoom;
    c.settings.nearFov=t.nearFov;
    c.settings.farFov=t.farFov;
    c.settings.spinPitch=t.spinPitch;
    c.settings.zoomToCursor=t.cursor;
    c.SetViewport({4,6},{t.width,t.height});
    c.SetPointer(t.x,t.y);
    eye.SetFPS(t.width/t.height);
    eye.SetLookAt({71,43,89},{64,0,64},{0,1,0});
    c.SetFov(1);
    c.SetAngles(t.yaw,t.pitch);
    c.targetYaw=2.75f;
    c.targetPitch=.85f;
    if (t.rotate) c.StartOrbit();
    c.resetting=t.reset;
    c.mode=t.mode;
    c.lockFocus=t.lockFocus;
    c.lockFov=t.lockFov;
    c.distance=t.range;
    c.SetTargetDistance(t.target);
    c.goal=t.goal;
    if (t.sample>=0) {
        draw::defaultIndicators.freeCamera=t.Free();
        c.controller=t.Controller();
        c.singlePrecisionZoom=t.singleZoom;
        c.controls.zoomSlowDown=t.Slow();
        c.controls.joyZoomSpeed=t.Rate();
        c.SetMouseMode(t.MouseMode());
        c.SetZoomScale(t.Scale());
        c.settings.controllerNearZoom=t.Near();
        c.joyStickDead=t.Dead();
        c.reticleDrift=t.Drift();
        c.pad.scrolled=t.Scrolled();
        c.pad.previousFocus=t.PreviousFocus();
        c.pad.previousGoal=t.PreviousGoal();
        c.pad.threshold=t.Threshold();
        c.pad.blend=.375f;
        for (int frame=0;frame<3;++frame) {
            c.AdvanceMouse(map,t.dt);
            if (t.singleZoom) { Print(c.Distance());continue; }
            Print(c.Distance());Print(c.TargetDistance());Print(c.Fov());Print(c.Pitch());Print(c.Yaw());
            Print(c.goal);Print(c.Focus());
            Print(c.pad.previousFocus);Print(c.pad.previousGoal);Print(c.pad.blend);
            Print(c.pad.follow);Print(unsigned(c.pad.scrolled));
        }
        draw::defaultIndicators.freeCamera=false;
        return;
    }
    for (int frame=0;frame<3;++frame) {
        c.AdvanceMouse(map,t.dt);
        c.RefreshView(t.cinematic);
        Print(c.Distance());Print(c.Fov());Print(c.Pitch());Print(c.Yaw());
        Print((unsigned(c.Rotated())<<8)|(unsigned(c.resetting)<<16));
        Print(c.goal);Print(c.Focus());Print(c.EyeRange());
        Print(eye.pose);Print(eye.matrices.projection);Print(eye.matrices.viewProjection);
    }
    for (unsigned i=0;i<4;++i) {
        c.controller=i&1;
        c.settings.adjustClamp=i&2;
        c.goal=t.goal;
        c.ClampFocus();
        Print(c.goal);
    }
}
} // namespace camframe
int main(int argc,char** argv) { return camframe::Run<Moho::HeightMap>(argc,argv,camframe::Check); }
