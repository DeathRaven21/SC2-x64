#include "camerafocus_native.h"
#include "cameraevents_fixture.h"
#include "../src/moho/CameraList.h"
#include "../src/moho/SimFrame.h"

namespace camfocus {
struct Events : Driver {
    using Driver::Driver;
    void Enable(bool enabled) { c.shake.Enable(enabled); }
    void Apply(const Shake (&shakes)[3],const Shot (&events)[4],bool active) {
        UserEntityMap entities;
        if (active) entities.emplace(103,units+3);
        SimFrame frame;
        for (const auto& e:shakes)
            frame.mCameraShakes.push_back({e.origin,e.radius,e.maximum,e.minimum,e.seconds});
        for (const auto& e:events)
            frame.mProjectileCameras.push_back({{e.launcher},{e.projectile},e.timeout});
        CameraList cameras;
        cameras.Add(c);
        cameras.Apply(entities,frame);
    }
    void Advance(float seconds) {
        c.AdvanceTarget(1,seconds);
        Show();
    }
    void Show() {
        Report();
        Print(c.tracking.delay);Print(U(c.tracking.waiting));
        const auto& e=c.shake.Source();
        Print(e.mPosition.x);Print(e.mPosition.y);Print(e.mPosition.z);
        Print(e.mRadius);Print(e.mMax);Print(e.mMin);Print(e.mDuration);
    }
};
} // namespace camfocus

int main(int argc,char** argv) {
    return camfocus::Run<Moho::HeightMap>(argc,argv,[](const auto& t,const auto& map) {
        camfocus::Events d(t,map);
        camfocus::Handoff(d,t);
    });
}
