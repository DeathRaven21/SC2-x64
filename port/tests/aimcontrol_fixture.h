#pragma once
#include "scm_fixture.h"
#include "../include/gpg/Geometry.h"

namespace aimtest {
using U=std::uint32_t;
using V=gpg::Vector3;
using floats::Print;
using floats::Bits;
using scmtest::Check;
inline void Show(U value) { std::printf("%x,",value); }
inline constexpr const char* init=R"lua(
weapon={log=''}
function weapon:OnStartTracking(label) self.log=self.log..'S'..label end
function weapon:OnStopTracking(label) self.log=self.log..'T'..label end
)lua";
inline constexpr const char* variables[]{"dbg_Ballistics","dbg_AimManipulator","UseAltBallistics"};
struct Data {
    U i;
    U arc;
    bool hasPhysics,gravity,seeker,lead,alt,yawOnly,motion,validate;
    float speed,reduce,interval,tolerance,center,range;
    int yaw,pitch,bone;
    V velocity;
    const char* label;
    const char* active;
    Data(U k) : i(k),arc(k%3),hasPhysics(k%7!=3),gravity(k%4!=0),seeker(k%5==1),
        lead(k%11!=4),alt(k%9<5),yawOnly(k%6==1),motion(k%4==1),validate(k%8==4),
        speed(k%7 ? 45.f:2.f),reduce(k%6 ? 40.f:0.f),interval((int(k%19)-4)*.123f),
        tolerance(k%3==1 ? 120.f:.01f),center(float(int(k%181)-90)),range(k%4 ? 155.f:180.f),
        yaw(k%17==3 ? -1:0),pitch(k%9 ? 1:-1),bone(k%8 ? 2:-1),velocity{.25f,.125f,-.5f},
        label(k&1 ? "Main":"Left turret secondary"),active(k%7==4 ? "other" : k&1 ? "MAIN":label) {
        // Update reads an uninitialized local speed when every bone is
        // missing. Exercise that fallback directly with a known sentinel.
        if (yaw<0 && pitch<0 && bone<0) bone=2;
    }
};
struct Tick {
    U j;
    V point,velocity;
    float step,offset;
    int delay;
    Tick(U j,floats::Random& rng) : j(j) {
        auto f=[&](U n) { return float(rng.Next()%n)/16; };
        point={12+f(48),f(112),3+f(112)};
        velocity=j==1 ? V{} : V{f(24)-.75f,f(12)-.375f,f(24)-.75f};
        step=j%3==1 ? .25f : j%3 ? .001f:3.1415927f;
        offset=f(5760)-180;
        delay=j%3==2 ? 3:0;
    }
};

template<class Driver> int Cases(U n) {
    Driver::Setup();
    floats::Random rng{0x707050};
    for (U k=0;k<n;++k) {
        scmtest::trial=k;
        scmtest::Generate(7*(k+1));
        Driver driver{Data(k)};
        driver.Configure();
        for (U j=0;j<14;++j) driver.Update(Tick(j,rng));
        driver.Finish();
        std::puts("");
    }
    Driver::Done();
    return 0;
}
} // namespace aimtest
