#pragma once
#include "STIEntityInfo.h"
#include "SimulationEnums.h"

namespace Moho {
// The shared display state has eight words. The first five describe the
// ordinary sensors. Cloak, radar stealth and sonar stealth have a different
// order here than in EIntel. Fields, jammer and spoof have no display word.
inline int EntitySensorIndex(EIntel kind) {
    int index;
    switch (kind) {
    case INTEL_Vision: case INTEL_WaterVision: case INTEL_Radar:
    case INTEL_Sonar: case INTEL_Omni: index=int(kind)-1; break;
    case INTEL_RadarStealth: index=5; break;
    case INTEL_SonarStealth: index=6; break;
    case INTEL_Cloak: index=7; break;
    default: return -1;
    }
    return index;
}

inline bool EntitySensorEnabled(const EntityAttributes& attributes,EIntel kind) { // 0xaae150
    const int index=EntitySensorIndex(kind);
    return index>=0 && (attributes.mWords[index]>>31)!=0;
}

} // namespace Moho
