#pragma once
#include "ConsoleVariables.h"
#include "LifeBars.h"

namespace Moho::draw {
struct LifeBarSettings {
    LifeBarStyle style;
    bool enabled=true,nisEnabled=true,forceEnemy=false;
    bool names=true,groups=true;
    unsigned nameColor=0xff00aa00,groupColor=0xff00aa00;
    std::string fontFace="Arial";
    int fontSize=12;
};
inline LifeBarSettings defaultLifeBars;

class LifeBarConsole {
public:
    explicit LifeBarConsole(Console&,LifeBarSettings& values=defaultLifeBars);
private:
    TConVar<float> heightVar,widthVar,distanceVar,offsetVar;
    TConVar<bool> enabledVar,nisEnabledVar,forceEnemyVar;
    TConVar<bool> namesVar;
    TConVar<unsigned> nameColorVar;
    TConVar<int> fontSizeVar;
    TConVar<std::string> fontFaceVar;
    TConVar<bool> groupsVar;
    TConVar<unsigned> groupColorVar;
    TConVar<float> blinkRateVar;
    TConVar<unsigned> highVar,mediumVar,lowVar;
    TConVar<float> highThresholdVar,lowThresholdVar;
    TConVar<unsigned> fuelVar,emptyFuelVar,shieldVar,progressVar;
};
} // namespace Moho::draw
