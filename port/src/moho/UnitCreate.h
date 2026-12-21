#pragma once

namespace Moho {
class Unit;
int ActiveUnitInstances();                                                    // 0x7a3d10
void CountUnitInstance(Unit&);
void ReleaseSpawnedUnit(Unit&);
} // namespace Moho
