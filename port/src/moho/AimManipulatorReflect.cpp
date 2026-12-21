#include "AimManipulatorReflect.h"
#include "AniActorReflect.h"
#include "AniManipulatorFields.h"
#include "ProjectileBlueprint.h"
#include "RWeakPtrType.h"
#include "Unit.h"
#include "WeaponBlueprint.h"

namespace Moho {
using namespace gpg;

const RProjectileBlueprint* ReadProjectileBlueprint(ReadArchive& a,RRef* owner) {
    auto* p=a.ReadPointer(owner);
    if (!p->mObj) return nullptr;
    auto ref=REF_UpcastStatic({p->mObj,p->mType},RTYPE_Of<RProjectileBlueprint>());
    return static_cast<RProjectileBlueprint*>(ref.mObj);
}

void WriteProjectileBlueprint(WriteArchive& a,const RProjectileBlueprint* bp,RRef* owner) {
    a.WritePointer(REF_MakeDynamic(const_cast<RProjectileBlueprint*>(bp)),kTrackUnowned,owner);
}

namespace {
// 0x70aba0, 0x70ae40. The weapon link controls whether a projectile ID is
// present. This updates the physics cache on both save and load while leaving
// the weapon's own projectile untouched. A null ID keeps the previous cache.
template<class Archive> void Transfer(Archive* a,void* object,int,RRef*) {
    using namespace ani_fields;
    auto& m=*static_cast<CAimManipulator*>(object);
    Field<IAniManipulator>(*a,m);
    Field<WeakPtr<Unit>>(*a,m.mUnit);
    Field<WeakPtr<UnitWeapon>>(*a,m.mWeapon);
    RRef owner{};
    if constexpr (std::is_same_v<Archive,ReadArchive>) {
        a->ReadString(&m.mLabel);
        m.mBlueprint=ReadWeaponBlueprint(*a,&owner);
    } else {
        a->WriteString(m.mLabel);
        WriteWeaponBlueprint(*a,m.mBlueprint,&owner);
    }
    if (auto* weapon=m.mWeapon.Get()) {
        owner={};
        auto* projectile=weapon->mProjectile;
        if constexpr (std::is_same_v<Archive,ReadArchive>) projectile=ReadProjectileBlueprint(*a,&owner);
        else WriteProjectileBlueprint(*a,projectile,&owner);
        if (projectile) m.mPhysics=&projectile->mPhysics;
    }
    Value(*a,m.mAimEnabled);
    Value(*a,m.mFrozen);
    Value(*a,m.mYaw);
    Value(*a,m.mPitch);
    Value(*a,m.mAimBone);
    Value(*a,m.mTracking);
    Value(*a,m.mYawCenter);
    Value(*a,m.mYawRange);
    Value(*a,m.mYawStep);
    Value(*a,m.mPitchCenter);
    Value(*a,m.mPitchRange);
    Value(*a,m.mPitchStep);
    Value(*a,m.mReady);
    Value(*a,m.mResetPoseTime);
    Value(*a,m.mResetPoseTimer);
    Field<Quaternionf>(*a,m.mYawRotation);
    Field<Quaternionf>(*a,m.mPitchRotation);
    Value(*a,m.mHeadingOffset);
}
} // namespace

void AIM_RegisterReflection() {
    CAimManipulator::RegisterTypes();
    ANIACTOR_RegisterReflection();
    WEAPON_RegisterReflection();
    PROJECTILE_RegisterReflection();
    static RWeakPtrType<UnitWeapon> weak(".?AV?$WeakPtr@VUnitWeapon@Moho@@@Moho@@"); // 0x75b820
    static SerSaveLoadHelper<CAimManipulator> data(Transfer<ReadArchive>,Transfer<WriteArchive>);
}
} // namespace Moho
