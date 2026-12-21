#include "UnitWeapon.h"
#include "AiAttacker.h"
#include "EntitySpatial.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "gpg/RectOps.h"

namespace Moho {
namespace {
// 0x67a520 defaults to true. Unit's adjustor at 0x7aef80 tests +0x758.
bool LargeFootprint(Entity& target,Unit* unit) {
    if (unit && !unit->HasUnitMotion()) return false;
    auto* fp=target.GetFootprint();
    return fp && (fp->mSizeX>1 || fp->mSizeZ>1);
}

bool InMeleeBand(const Unit& source,const Entity& target) {
    auto* fp=source.GetFootprint();
    auto* shape=target.mSpatial ? target.mSpatial->collision.get() : nullptr;
    if (!fp || !shape) return false;
    const auto& p=source.GetPosition();
    const auto cell=SOCellPos::FromCenter({p.x,p.z},fp->mSizeX,fp->mSizeZ);
    const float x=fp->mSizeX*.5f,z=fp->mSizeZ*.5f;
    draw::Box3f bounds{{cell.x+x,0,cell.z+z},{{1,0,0},{0,1,0},{0,0,1}},{x+1,1000,z+1}};
    float depth=0;
    if (!shape->IntersectBox(bounds,depth)) return false;
    bounds.extent={x,1000,z};
    return !shape->IntersectBox(bounds,depth);
}
} // namespace

int UnitWeapon::MeleeRangeCheck(Entity& target,float* distanceSq) const {
    auto* unit=target.AsUnit();
    const auto& p=mUnit->GetPosition();
    const auto& q=target.mVariable.mTransform28.position;
    bool hit=false;
    if (LargeFootprint(target,unit)) hit=InMeleeBand(*mUnit,target);
    else if (unit && unit->GetUnitBlueprint() && mUnit->GetUnitBlueprint()) {
        // The rectangular branch always uses the blueprint's primary dimensions.
        auto b=unit->GetUnitBlueprint()->FootprintBounds({q.x,q.z});
        auto a=mUnit->GetUnitBlueprint()->FootprintBounds({p.x,p.z});
        hit=gpg::Touches(a,b);
    }
    if (distanceSq) {
        float dx=p.x-q.x,dz=p.z-q.z;
        *distanceSq=hit ? 1.f : dz*dz+dx*dx;
    }
    return hit ? 0 : 3;
}

int UnitWeapon::RangeCheck(Entity* entity) const {
    if (!entity) return 3;
    if (mAttacker && mAttacker->UsesMeleeRange()) return MeleeRangeCheck(*entity);
    return RangeCheck(entity->mVariable.mTransform28.position);
}

int UnitWeapon::RangeCheck(const CAiTarget& target,float* distanceSq) const {
    if (mAttacker && mAttacker->UsesMeleeRange())
        if (auto* entity=target.Resolve()) return MeleeRangeCheck(*entity,distanceSq);
    return RangeCheck(target.Position(true),distanceSq);
}
} // namespace Moho
