#include "UnitWeapon.h"
#include "CommandPath.h"
#include "EntityBlueprint.h"
#include "ReconBlip.h"
#include "STIMap.h"
#include "WeaponBlueprint.h"
#include <climits>

namespace Moho {
namespace {
bool WaterTest(Entity& e,TargetWaterSide side) {
    // Even a caller discarding the chosen bone must advance the simulation
    // RNG when the unit supplies a nonempty list of eligible bones.
    int index=-1;
    if (auto* unit=e.AsUnit()) return unit->SelectTargetBone(index,side);
    if (auto* blip=e.AsBlip()) return blip->SelectTargetBone(index,side);
    return false;
}

int Coordinate(float n) { return n>=-0x1p31f && n<0x1p31f ? int(n) : INT_MIN; }
bool Allowed(const Sim& sim,gpg::Vector3 p,EPathMoveType type) {
    return PathAllowed(sim,Coordinate(p.x),Coordinate(p.z),type,0xfe);
}
} // namespace

bool UnitWeapon::CanTarget(Entity* e) const {
    if (!e || (mBlueprint->mIgnoreIfDisabled && !mEnabled)) return false;
    const auto layer=e->mVariable.mLayer;
    if (!(layer&mFlags7C)) return false;
    if (layer==LAYER_Seabed) {
        if (mBlueprint->mAboveWaterTargetsOnly) {
            if (!WaterTest(*e,TargetWaterSide::Above)) return false;
        } else if (mBlueprint->mBelowWaterTargetsOnly && !WaterTest(*e,TargetWaterSide::Below)) {
            return false;
        }
    }
    if (!e->mConstant.mBlueprint) return false;

    // The iterator comparisons in 0x7e5ec0 / 0x7eb710 use only the ordinal.
    const auto id=unsigned(e->mConstant.mBlueprint->mBlueprintOrdinal);
    auto excluded=mBlueprint->mTargetRestrictByLayer.Get(layer);
    if (excluded.mSet.Contains(id) || mTargetRestrictDisallow.mSet.Contains(id)) return false;
    if (!mTargetRestrictOnlyAllow.empty() && !mTargetRestrictOnlyAllow.mSet.Contains(id)) return false;

    auto type=mBlueprint->mTargetPathType;
    return type==PMT_Count || (!e->HasCategory("STRUCTURE") && mSim &&
                               Allowed(*mSim,e->mVariable.mTransform28.position,type));
}

bool UnitWeapon::CanTarget(const CAiTarget& target) const {
    if (target.mType==STITARGET_None || (mBlueprint->mIgnoreIfDisabled && !mEnabled)) return false;
    if (target.mType==STITARGET_Entity) return CanTarget(target.Resolve());
    if (target.mType!=STITARGET_Position) return true;
    if (mBlueprint->mCannotAttackGround) return false;

    const auto p=target.Position(false);
    auto type=mBlueprint->mTargetPathType;
    if (type!=PMT_Count && (!mSim || !Allowed(*mSim,p,type))) return false;
    const auto* map=mUnit && mUnit->mSim ? mUnit->mSim->mMap : nullptr;
    if (!map) return false;
    const float height=float(map->TerrainHeight(p.x,p.z));
    const float water=map->WaterElevation();
    return (height>water && (mFlags7C&LAYER_Land)) ||
           (height<water && (mFlags7C&LAYER_Water));
}
} // namespace Moho
