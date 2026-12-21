#include "UnitWeapon.h"
#include "DrawBounds.h"
#include "DrawMath.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include "WeaponBlueprint.h"

namespace Moho {
gpg::Vector3 UnitWeapon::AimForward() const {
    const auto q=mAimBone<0 ? mUnit->GetTransform().rotation : mUnit->WorldPose(mAimBone).rotation;
    return {2*(q.w*q.y+q.z*q.x),2*(q.z*q.y-q.w*q.x),1-2*(q.y*q.y+q.x*q.x)};
}

bool UnitWeapon::CanFireAt(const CAiTarget& target) const {
    const Unit& u=*mUnit;
    if (u.mUnitVariable.mUnknown04[2] || u.HasState(UNITSTATE_Busy) ||
        u.HasState(UNITSTATE_InKnockback)) return false;
    const auto& bp=*u.GetUnitBlueprint();
    if (bp.mAir.mCanFly && u.mVariable.mLayer!=LAYER_Air) return false;
    const auto& weapon=*mBlueprint;
    if (bp.mAI.mAttacker.mNeedUnpack && weapon.mWeaponUnpacks) {
        if (weapon.mWeaponUnpackLocksMotion && !u.HasState(UNITSTATE_Immobile)) return false;
        if (u.HasState(UNITSTATE_Unpacking)) return false;
    }
    if (weapon.mAboveWaterFireOnly || weapon.mBelowWaterFireOnly) {
        if (!u.mSim || !u.mSim->mMap) return false;
        const bool above=AimPosition().y>u.mSim->mMap->WaterElevation();
        if ((weapon.mAboveWaterFireOnly && !above) || (weapon.mBelowWaterFireOnly && above))
            return false;
    }

    if (bp.mAir.mWinged) {
        if (weapon.mAutoInitiateAttackCommand) {
            auto v=u.GetVelocity();
            float speed=float(draw::Sqrt(v.x*v.x+v.y*v.y+v.z*v.z)*10);
            if (speed<double(u.GetAttributes().mValues[2])*bp.mAir.mMaxAirspeed*.25) return false;
        }
        if (weapon.mNeedToComputeBombDrop && target.IsValid()) {
            if (!u.HasState(UNITSTATE_MakingAttackRun) || !u.mUnitMotion ||
                bp.mPhysics.mAttackElevation*.75f>u.mUnitMotion->mVerticalOffset) return false;
            const auto p=target.Position(false);
            float x=p.x-u.GetPosition().x,z=p.z-u.GetPosition().z;
            double distance=draw::Sqrt(z*z+x*x);
            if (distance>weapon.mMaxRadius) return false;
            // The x87 result is narrowed after the maximum-radius comparison.
            if (float(distance)>weapon.mMinRadius) {
                auto forward=draw::RotationAxes(u.GetTransform().rotation).row[2];
                gpg::Vector3 direction{x,0,z};
                draw::Normalize(direction);
                if (forward.z*direction.z+forward.x*direction.x+direction.y*0.f<.866f) return false;
            }
        }
    }
    return mAimReady;
}
} // namespace Moho
