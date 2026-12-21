#include "ProjectileAttributes.h"
#include "AimManipulatorReflect.h"
#include "BlueprintType.h"
#include "ProjectileBlueprint.h"
#include "SerializedEnum.h"
#include "../gpg/FloatMath.h"

namespace Moho {
using namespace gpg;

// A negative override selects the blueprint scalar without consuming
// another random draw. Zero and unordered values are explicit overrides.
float CProjectileAttributes::MaxZigZag() const {
    return mMaxZigZag<0 ? mBlueprint->mPhysics.mMaxZigZag : mMaxZigZag;
}
float CProjectileAttributes::ZigZagFrequency() const {
    return mZigZagFrequency<0 ? mBlueprint->mPhysics.mZigZagFrequency : mZigZagFrequency;
}
float CProjectileAttributes::DetonateAboveHeight() const {
    return mDetonateAboveHeight<0 ? mBlueprint->mPhysics.mDetonateAboveHeight : mDetonateAboveHeight;
}
float CProjectileAttributes::DetonateBelowHeight() const {
    return mDetonateBelowHeight<0 ? mBlueprint->mPhysics.mDetonateBelowHeight : mDetonateBelowHeight;
}

namespace {
void Load(ReadArchive* a,void* p,int,RRef*) {                                  // 0x78e250
    auto& v=*static_cast<CProjectileAttributes*>(p);
    RRef owner{};
    v.mBlueprint=ReadProjectileBlueprint(*a,&owner);
    a->ReadFloat(&v.mMaxZigZag);
    a->ReadFloat(&v.mZigZagFrequency);
    a->ReadFloat(&v.mDetonateAboveHeight);
    a->ReadFloat(&v.mDetonateBelowHeight);
}
void Save(WriteArchive* a,void* p,int,RRef*) {                                 // 0x78e2b0
    auto& v=*static_cast<CProjectileAttributes*>(p);
    RRef owner{};
    WriteProjectileBlueprint(*a,v.mBlueprint,&owner);
    a->WriteFloat(LoadX87(v.mMaxZigZag));
    a->WriteFloat(LoadX87(v.mZigZagFrequency));
    a->WriteFloat(LoadX87(v.mDetonateAboveHeight));
    a->WriteFloat(LoadX87(v.mDetonateBelowHeight));
}
} // namespace

void CProjectileAttributes::RegisterReflection() {
    PROJECTILE_RegisterReflection();
    detail::RegisterSerializedEnum<EProjectileImpactEvent>(
        "EProjectileImpactEvent",".?AW4EProjectileImpactEvent@Moho@@");
    static BlueprintType<CProjectileAttributes> type(
        "CProjectileAttributes",".?AVCProjectileAttributes@Moho@@",nullptr);
    static SerSaveLoadHelper<CProjectileAttributes> data(Load,Save);
}
} // namespace Moho
