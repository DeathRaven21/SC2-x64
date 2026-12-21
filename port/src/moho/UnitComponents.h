#pragma once
#include "UnitEnums.h"

namespace Moho {
class Unit;
class Entity;

// Creation and resurrection install the same components in different orders.
void InstallUnitMotion(Unit&,ERuleBPUnitMovementType);                         // 0x798e10
void InstallUnitQueues(Unit&);
void InstallUnitDispatchers(Unit&);
void InstallUnitTransport(Unit&);
void InstallUnitWeapons(Unit&,bool restoring);
void InstallUnitSilo(Unit&);
void InstallUnitBuilder(Unit&);
void ResurrectEntity(Entity&,float fraction);                                  // 0x75ffc0
} // namespace Moho
