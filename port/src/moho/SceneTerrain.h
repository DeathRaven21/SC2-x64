#pragma once
#include "DrawMath.h"
#include "STIMap.h"

namespace Moho::draw {
inline Point2 SceneDimensions(const STIMap& map) {                              // 0x9fe4d0
    return {float(unsigned(map.Width())),float(unsigned(map.Height()))};
}
inline float SceneWaterHeight(const STIMap& map) {                              // 0x9fe520
    return map.WaterElevation();
}
} // namespace Moho::draw