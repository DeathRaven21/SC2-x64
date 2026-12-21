#pragma once
#include "CommandTargetReflect.h"
#include "SimulationEnums.h"
#include <vector>

namespace Moho {
class UnitWeapon;
struct BeamHit {
    EImpactType kind=IMPACT_Invalid;
    CAiTarget target;
    ScopedWeakPtr<Entity> entity;
    gpg::Vector3 position{};
    float length=0;
};
void TraceWeaponBeam(UnitWeapon&,std::vector<BeamHit>&,gpg::Vector3 origin,
                     gpg::Vector3 direction,float spread);                    // 0x7e0020
} // namespace Moho
