#include "camerafocus_native.h"
#include "camview_fixture.h"
#include "../src/moho/CameraLua.h"
#include "../src/moho/DebugDraw.h"
#include "../src/moho/Joystick.h"
#include "../src/moho/SharedRandom.h"
#include "../src/moho/UserWorldView.h"

namespace camfocus {
static SharedRandom stream(1597283321,0x461211u);

struct Device : gpg::ial::Device {
    struct Pad : gpg::ial::Controller {
        explicit Pad(const ViewCase& sample) {
            current_.leftMotor.speed=sample.Left();
            current_.rightMotor.speed=sample.Right();
        }
        bool Poll() override { std::abort(); }
        void UpdateVibration() override { std::abort(); }
    };
    gpg::ial::DeviceContext context;
    explicit Device(const ViewCase& sample) { context.AddController(new Pad(sample)); }
    gpg::ial::DeviceContext& GetContext() override { return context; }
    U Status() const override { return 0; }
    U Poll() override { std::abort(); }
    void Refresh() override { std::abort(); }
};

void Sample(const Trial& t,const HeightMap& heights) {
    ViewCase sample{{t}};
    Device device(sample);
    Joystick stick(&device);
    stick.Aggregate().Select(0);
    draw::DebugDraw queue;
    WorldCursor cursor;
    cursor.position=sample.Cursor();
    WorldController pad;
    pad.firstBlock=sample.FirstBlock();
    pad.secondActive=sample.SecondActive();
    pad.secondBlock=sample.SecondBlock();
    pad.thirdActive=sample.ThirdActive();
    pad.thirdBlock=sample.ThirdBlock();
    Driver d(t,heights);
    auto& c=d.c;
    c.controller=false;
    c.lockFocus=c.lockFov=true;
    c.goal=t.point;
    c.Advance(d.terrain,0,0);
    c.shake.Advance(0);
    c.controller=sample.Controller();
    c.input.controller=&pad;
    c.input.allowFocusChange=sample.Allow();
    c.input.joystick=&stick;
    c.input.debug=&queue;
    if (sample.Active()) c.input.cursor=&cursor;
    c.defeated=sample.Defeated();
    c.tracking.name=sample.Name();
    c.SetOrthographic(sample.Ortho());
    c.SetMouseMode(sample.Mouse());
    c.lockFocus=t.lockFocus;
    c.destroyed=sample.Destroyed();
    c.controls.fpsMode=sample.FPS();
    c.controls.snapLine=sample.Snap();
    c.controls.showFocus=sample.Focus();
    c.controls.showTarget=sample.Target();
    c.controls.fixedDistance=sample.Fixed();
    c.controls.minNearClip=sample.Clip();
    CameraMinNearClipNIS=sample.CinematicClip();
    c.SetAngles(t.yaw,sample.Pitch());
    c.SetFov(t.lens);
    c.distance=sample.Range();
    c.SetPointer(sample.X(),sample.Y());
    c.goal=t.Unit(2);
    auto event=sample.Tremor();
    c.shake.Start({event.position,event.radius,event.maximum,event.minimum,event.duration});

    Print(U(c.input.Vibrating()));
    c.RefreshView(sample.NIS(),&stream);
    Print(c.EyeRange());
    PrintView(c.View());
    PrintView(c.OtherView());
    Print(stick.GetController()->GetControllerState());
    Print(stick.GetStatus().cooldown);
    Print(U(queue.lines.size()));
    for (const auto& segment:queue.lines) Print(segment);
    Print(stream.Next());
}
} // namespace camfocus
int main(int argc,char** argv) { return camfocus::Run<Moho::HeightMap>(argc,argv,camfocus::Sample); }
