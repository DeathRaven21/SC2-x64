#pragma once
#include "ScopedWeakPtr.h"
#include "gpg/Geometry.h"

namespace Moho {
class Unit;
class Entity;
class RUnitBlueprint;

// The builder, blueprint and position correspond to the task's +1c, +80
// and +84 members. The builder owns neither the props nor the found unit.
struct MobileBuildSite {
    Unit& builder;
    RUnitBlueprint& blueprint;
    gpg::Vector3 position;
    Unit* InProgress() const;                                                 // 0x6c12f0
    void RemoveWreckage(ScopedWeakPtr<Entity>& retained,float& bonus) const;  // 0x6c1520
    void KillObstacles() const;                                               // 0x6c1a80
};
} // namespace Moho
