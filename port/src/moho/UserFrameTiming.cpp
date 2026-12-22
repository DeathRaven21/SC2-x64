#include "UserFrameTiming.h"
#include "ClientManager.h"
#include "SimDriver.h"
#include "SimulationTime.h"
#include <cmath>
#include <limits>

namespace Moho {
float UserFrameTiming::Rate(int speed,float skew) {
    const float base=GameSpeedMultiplier(speed);
    const float minimum=1.f/skewMax;
    // The upper comparison sees the power before its single precision
    // spill. The lower comparison uses the rounded value.
    const double correction=std::pow(double(skewBase),-double(skew));
    const float limited=correction<skewMax ? float(correction) : skewMax;
    return (minimum>limited ? minimum : limited)*base;
}

float UserFrameTiming::Rate(const CSimDriver* driver) {
    if (!driver) return 1.f;
    const auto speed=driver->Clients().EffectiveGameSpeed();
    return Rate(speed,driver->Slot2C());
}

float UserFrameTiming::Delay(const CSimDriver* driver,bool held,bool complete,float fraction) {
    if (held && complete) return std::numeric_limits<float>::infinity();      // 0x108d8c0
    if (fraction>=1.f) return 0.f;
    return (1.f-fraction)/(Rate(driver)*10.f);
}
} // namespace Moho
