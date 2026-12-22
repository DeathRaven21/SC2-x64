#pragma once
#include "TerrainDraw.h"

namespace Moho::draw {

// Keep distance and alignment separately. The heap and partition paths
// both read the light radius at comparison time.
struct UnitLightCandidate {                                                   // 0x9d56f0
    const TerrainLight* light;
    float distance,alignment;

    float Score() const {
        return distance/light->radius-light->radius*.1f+(alignment+1.f)*.5f;
    }
    bool operator<(const UnitLightCandidate& other) const { return Score()<other.Score(); }
};
} // namespace Moho::draw