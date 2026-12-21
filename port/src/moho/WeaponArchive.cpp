#include "WeaponArchive.h"
#include "AimManipulatorReflect.h"
#include "AniManipulatorFields.h"
#include "AttackerTypes.h"
#include "FireWeaponReflect.h"
#include "ProjectileBlueprint.h"
#include "RWeakPtrType.h"
#include "SimReflect.h"
#include "SimulationEnums.h"
#include "Unit.h"
#include "UnitWeapon.h"

namespace Moho {
namespace {
using namespace gpg;

void Construct(ReadArchive*,int,RRef*,SerConstructResult* out) {              // 0x7e1920
    out->SetUnowned(REF_MakeDynamic(new UnitWeapon),0);
}
void Delete(void* p) { delete static_cast<UnitWeapon*>(p); }                  // 0x7e8820

// 0x7ea480, 0x7ea7c0. Only the firing task is owned here. Its back
// reference resolves to the weapon already in the archive's pointer table.
template<class Archive> void Transfer(Archive* a,void* p,int,RRef*) {
    using namespace ani_fields;
    constexpr bool reading=std::is_same_v<Archive,ReadArchive>;
    auto& w=*static_cast<UnitWeapon*>(p);
    Field<CScriptEvent>(*a,w);
    RRef sim{},bp{},projectile{},attacker{},unit{},task{};
    if constexpr (reading) {
        ReadSim(*a,w.mSim,&sim);
        w.mBlueprint=ReadWeaponBlueprint(*a,&bp);
        w.mProjectile=ReadProjectileBlueprint(*a,&projectile);
        ReadAttacker(*a,w.mAttacker,&attacker);
    } else {
        WriteSim(*a,w.mSim,&sim);
        WriteWeaponBlueprint(*a,w.mBlueprint,&bp);
        WriteProjectileBlueprint(*a,w.mProjectile,&projectile);
        WriteAttacker(*a,w.mAttacker,&attacker);
    }
    Field(*a,w.mAttributes);
    if constexpr (reading) w.mUnit=RWeakPtrType<Unit>::ReadTarget(a,&unit);
    else RWeakPtrType<Unit>::WriteTarget(a,w.mUnit,&unit);
    Value(*a,w.mIndex);
    Value(*a,w.mAimBone);
    Value(*a,w.mEnabled);
    if constexpr (reading) a->ReadString(&w.mAimLabel);
    else a->WriteString(w.mAimLabel);
    Field(*a,w.mTarget);
    if constexpr (reading) {
        CFireWeaponTask* next=nullptr;
        ReadOwnedFireTask(*a,next,&task);
        if (next!=w.mTask.get()) w.mTask.reset(next);
    } else WriteOwnedFireTask(*a,w.mTask.get(),&task);
    Value(*a,w.mAimReady);
    Field(*a,w.mTargetRestrictDisallow);
    Field(*a,w.mTargetRestrictOnlyAllow);
    auto flags=ELayer(w.mFlags7C);
    Field(*a,flags);
    if constexpr (reading) w.mFlags7C=unsigned(flags);
    Value(*a,w.mFiringRandomness);
    Field(*a,w.mTargetPriorities);
    Field(*a,w.mBlackList);
    Value(*a,w.mMissCount);
    Value(*a,w.mHasFiringSolution);
    Value(*a,w.mTrajectoryClear);
    Field(*a,w.mAimDirection);
    Value(*a,w.mAimSpeed);
    int counter=int(w.mAimCounter);
    Value(*a,counter);
    if constexpr (reading) w.mAimCounter=unsigned(counter);
}
} // namespace

void UNITWEAPON_RegisterReflection() {
    SIM_RegisterReflection();
    SIM_RegisterEnums();
    FIRETASK_RegisterReflection();
    ATTACKER_RegisterTypes();
    TARGET_RegisterReflection();
    PROJECTILE_RegisterReflection();
    CWeaponAttributes::RegisterReflection();
    BLACKLIST_RegisterReflection();
    WEAPONPRIORITY_RegisterReflection();
    static SerConstructHelper<UnitWeapon> constructor(Construct,Delete);
    static SerSaveLoadHelper<UnitWeapon> fields(Transfer<ReadArchive>,Transfer<WriteArchive>);
}
} // namespace Moho
