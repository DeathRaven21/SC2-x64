#pragma once
#include "ConsoleVariables.h"
#include "StrategicIconPass.h"

namespace Moho::draw {
class StrategicIconConsole {
public:
    explicit StrategicIconConsole(Console&,StrategicIconSettings& values=defaultStrategicIcons);
private:
    TConVar<bool> enabledVar;
    TConVar<bool> nisEnabledVar;
    TConVar<float> blinkRateVar;
    TConVar<float> blinkDurationVar;
    TConVar<bool> alwaysVar;
    TConVar<float> scaleVar;
    TConVar<bool> clumpingIconsVar;
    TConVar<bool> useZoomVar;
    TConVar<float> clumpingAlphaVar;
    TConVar<float> zoomDistanceVar;
};
} // namespace Moho::draw
