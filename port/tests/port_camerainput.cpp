#include "../src/moho/CameraImpl.h"
#include "camerainput_fixture.h"

namespace caminput {
using namespace Moho;
void Check(const Trial& t) {
    CameraImpl c(t.w,t.h);
    auto& eye=c.View();
    c.playable={12,8,t.w-28,t.h-60};
    c.controller=t.controller;
    c.defeated=t.defeated;
    c.settings.farZoom=t.limit;
    c.settings.spinPitch=t.changePitch;
    c.mode=t.mode;
    c.SetExpanded(t.expanded);
    c.SetViewport({2,6},{t.width,t.height});
    draw::Point2 pos{},size{};
    c.GetViewport(pos,size);
    Print(pos);Print(size);Print(c.pointer);
    Print(c.OtherView().origin);Print(c.OtherView().size);
    if (t.fps) eye.SetFPS(t.width/t.height);
    else eye.SetOrthographic(160,90,1,512);
    eye.SetLookAt({71,43,89},{64,0,64},{0,1,0});
    c.SetLOD(t.lod);
    Print(c.OtherView().lod);Print(eye.lod);Print(eye.pixel);
    c.SetPointer(t.dx,t.dy);
    Print(c.pointer);
    c.SetStickStrength(t.dx);
    Print(c.strength);
    c.distance=82;
    Print(c.Distance());
    Print(c.MaxDistance());Print(c.MaxDistance(false,true));
    Print(c.MaxDistance(true,false));Print(c.MapDistance());
    c.SetTargetDistance(t.zoom);
    c.Zoom(t.steps);
    Print(c.TargetDistance());Print(c.lastWheel);
    c.Zoom(-t.steps);
    Print(c.TargetDistance());Print(c.lastWheel);
    c.Reset();
    Print(unsigned(c.Rotated()));Print(unsigned(c.resetting));Print(c.mode);
    c.SetPitch(t.pitch);
    c.SetYaw(t.yaw);
    c.Orbit(t.dx,t.dy);
    Print(c.Pitch());Print(c.Yaw());
    Print(unsigned(c.Rotated()));Print(unsigned(c.resetting));
    c.Reset();
    Print(unsigned(c.Rotated()));Print(unsigned(c.resetting));Print(c.mode);
    c.StartOrbit();
    Print(unsigned(c.Rotated()));Print(unsigned(c.resetting));
    c.Adjust(t.steps);
    Print(eye.pose);
    c.Translate(t.dx,t.dy);
    Print(eye.pose);
    c.Pan(t.dx*.1f,t.dy*.1f);
    Print(eye.pose);
    Print(eye.matrices.viewProjection);
    Print(c.WorldWidth({75,16,80}));
    auto p=c.Project({75,16,80});
    Print(p);Print(c.ScreenRay(p));
}
} // namespace caminput
int main(int argc,char** argv) { return caminput::Run(argc,argv,caminput::Check); }
