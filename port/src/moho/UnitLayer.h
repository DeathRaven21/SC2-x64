#pragma once
#include "SimulationEnums.h"
#include "gpg/Geometry.h"

namespace Moho {
class Entity;
class Unit;

ELayer ResolveEntityLayer(const Entity&,const gpg::Vector3& position,ELayer previous);
ELayer ResolveUnitLayer(const Unit&,const gpg::Vector3& position,ELayer previous); // 0x701370
} // namespace Moho
