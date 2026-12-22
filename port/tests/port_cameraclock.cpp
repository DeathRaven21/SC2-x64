#include "cameraclock_fixture.h"
#include "../src/moho/CameraImpl.h"
#include "gpg/Time.h"

namespace camclock {
using namespace Moho;
struct Native {
    CameraImpl camera{1,1};
    void Set(int tick,float fraction,bool session) {
        GameTimeSource::Sample sample;
        if (session) sample=[=]{ return GameTimeSource::Frame{tick,fraction}; };
        camera.InstallClocks(std::move(sample));
    }
    double Time(int clock) {
        camera.gameClock=clock;
        return camera.MotionTime();
    }
};
} // namespace camclock

int main(int argc,char** argv) {
    // Use the monotonic fallback in GetTicks with deterministic increments.
    gpg::time::gLastTicks=INT64_C(1)<<61;
    gpg::time::gFrequency=8;
    gpg::time::gSecondsPerTick=.125f;
    return camclock::Cases<camclock::Native>(argc,argv);
}
