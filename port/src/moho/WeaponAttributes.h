#pragma once
#include "gpg/Archive.h"
#include "gpg/Geometry.h"
#include <limits>
#include <string>
#include <utility>

namespace Moho {
class RWeaponBlueprint;

// A weapon keeps its current attributes separately from its blueprint.
// Both squared limits also appear independently in saved data.
class CWeaponAttributes {
public:
    CWeaponAttributes()=default;                                              // 0x7dc1f0
    explicit CWeaponAttributes(const RWeaponBlueprint&);                       // 0x7dc0e0
    static void RegisterReflection();

    std::string Label() const;                                                 // 0x692990
    void SetMinRadius(float r) { mMinRadius=r;mMinRadiusSq=r*r; }             // 0x7dc2b0
    void SetMaxRadius(float r) { mMaxRadius=r;mMaxRadiusSq=r*r; }             // 0x7dc2d0
    void SetDamageType(std::string value) { mDamageType=std::move(value); }   // 0x7dc300
    std::string DamageType() const { return mDamageType; }                     // 0x7dc3f0

    const RWeaponBlueprint* mBlueprint=nullptr;
    float mCriticalChance=0,mCriticalDamageMultiplier=2;
    float mDamage=0,mDamageRadius=0;
    float mFiringTolerance=.01f,mRateOfFire=1;
    float mMinRadius=0,mMaxRadius=0;
    float mMinRadiusSq=0,mMaxRadiusSq=0;
    float mMaxHeightDiff=std::numeric_limits<float>::infinity();
    float mRequiresEnergy=0,mRequiresMass=0;
    float mStunChance=0,mStunDuration=1;
    gpg::Vector3 mOffset{};
    std::string mDamageType;
};

const RWeaponBlueprint* ReadWeaponBlueprint(gpg::ReadArchive&,gpg::RRef* owner); // 0x70b440
void WriteWeaponBlueprint(gpg::WriteArchive&,const RWeaponBlueprint*,gpg::RRef* owner); // 0x70b4a0
} // namespace Moho
