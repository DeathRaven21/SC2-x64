#include "Entity.h"
#include "CollisionBeam.h"
#include "Prop.h"
#include "Unit.h"
#include "UnitMesh.h"

namespace Moho {

IUnit* Entity::AsIUnit() { return AsUnit(); }                                 // 0x794aa0

CollisionBeam* Entity::AsCollisionBeam() { return dynamic_cast<CollisionBeam*>(this); }

NavigationAgent* Entity::GetNavigationAgent() {                              // 0x794ab0
    auto* unit=AsUnit();
    return unit ? unit->mNavigationAgent : nullptr;
}

float Entity::GetUniformScale() const {
    if (auto* unit=dynamic_cast<const Unit*>(this)) return UnitMeshScale(*unit);
    if (auto* prop=dynamic_cast<const Prop*>(this)) return prop->GetUniformScale();
    return 1.f;
}

float Entity::Materialize(float amount) {
    if (auto* unit=AsUnit()) return unit->Materialize(amount);
    if (auto* prop=AsProp()) return prop->Materialize(amount);
    return 0.f;
}

} // namespace Moho
