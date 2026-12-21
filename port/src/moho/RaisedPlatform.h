#pragma once
#include "gpg/Geometry.h"
#include "NavigationAgent.h"

namespace Moho {
class Unit;
struct RaisedPlatformData {
    std::unique_ptr<NavigationAgent> entry;                                   // Unit +0x76c
    gpg::AxisAlignedBox bounds{};                                             // Unit +0x770
};
float RaisedPlatformHeight(const Unit* platform,gpg::Vector3 position);        // 0x7016c0
} // namespace Moho
