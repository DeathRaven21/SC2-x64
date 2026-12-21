#include "WeaponAttributes.h"
#include "BlueprintType.h"
#include "BoundsReflect.h"
#include "WeaponBlueprint.h"
#include "../gpg/FloatMath.h"

namespace Moho {
using namespace gpg;

CWeaponAttributes::CWeaponAttributes(const RWeaponBlueprint& bp)
    : mBlueprint(&bp),mCriticalChance(LoadX87(bp.mCriticalChance)),
      mCriticalDamageMultiplier(LoadX87(bp.mCriticalDamageMultiplier)),
      mDamage(LoadX87(bp.mDamage)),mDamageRadius(LoadX87(bp.mDamageRadius)),
      mFiringTolerance(LoadX87(bp.mFiringTolerance)),mRateOfFire(LoadX87(bp.mRateOfFire)),
      mMaxHeightDiff(LoadX87(bp.mMaxHeightDiff)),mRequiresEnergy(LoadX87(bp.mRequiresEnergy)),
      mRequiresMass(LoadX87(bp.mRequiresMass)),mStunChance(LoadX87(bp.mStunChance)),
      mStunDuration(LoadX87(bp.mStunDuration)),mDamageType(bp.mDamageType) {
    SetMinRadius(LoadX87(bp.mMinRadius));
    SetMaxRadius(LoadX87(bp.mMaxRadius));
}

std::string CWeaponAttributes::Label() const {
    return mBlueprint ? mBlueprint->mLabel : std::string{};
}

const RWeaponBlueprint* ReadWeaponBlueprint(ReadArchive& a,RRef* owner) {
    auto* p=a.ReadPointer(owner);
    if (!p->mObj) return nullptr;
    return static_cast<RWeaponBlueprint*>(REF_UpcastStatic({p->mObj,p->mType},RTYPE_Of<RWeaponBlueprint>()).mObj);
}

void WriteWeaponBlueprint(WriteArchive& a,const RWeaponBlueprint* bp,RRef* owner) {
    a.WritePointer(REF_MakeDynamic(const_cast<RWeaponBlueprint*>(bp)),kTrackUnowned,owner);
}

namespace {
void Transfer(ReadArchive& a,float& v) { a.ReadFloat(&v); }
void Transfer(WriteArchive& a,float v) { a.WriteFloat(LoadX87(v)); }
void Transfer(ReadArchive& a,std::string& s) { a.ReadString(&s); }
void Transfer(WriteArchive& a,const std::string& s) { a.WriteString(s); }

template<class Archive> void Values(Archive& a,CWeaponAttributes& w) {
    Transfer(a,w.mFiringTolerance);
    Transfer(a,w.mRateOfFire);
    Transfer(a,w.mMinRadius);
    Transfer(a,w.mMaxRadius);
    Transfer(a,w.mMinRadiusSq);
    Transfer(a,w.mMaxRadiusSq);
    Transfer(a,w.mDamageType);
    Transfer(a,w.mDamageRadius);
    Transfer(a,w.mDamage);
    Transfer(a,w.mRequiresEnergy);
    Transfer(a,w.mRequiresMass);
    Transfer(a,w.mCriticalChance);
    Transfer(a,w.mCriticalDamageMultiplier);
    Transfer(a,w.mMaxHeightDiff);
    Transfer(a,w.mStunChance);
    Transfer(a,w.mStunDuration);
}

void Load(ReadArchive* a,void* p,int,RRef*) {                                  // 0x7ea090
    auto& w=*static_cast<CWeaponAttributes*>(p);
    RRef owner{},offset{};
    w.mBlueprint=ReadWeaponBlueprint(*a,&owner);
    Values(*a,w);
    a->Read(RTYPE_Of<Vector3>(),&w.mOffset,&offset);
}
void Save(WriteArchive* a,void* p,int,RRef*) {                                 // 0x7ea1c0
    auto& w=*static_cast<CWeaponAttributes*>(p);
    RRef owner{},offset{};
    WriteWeaponBlueprint(*a,w.mBlueprint,&owner);
    Values(*a,w);
    a->Write(RTYPE_Of<Vector3>(),&w.mOffset,&offset);
}
} // namespace

void CWeaponAttributes::RegisterReflection() {
    BOUNDS_RegisterReflection();
    WEAPON_RegisterReflection();
    static BlueprintType<CWeaponAttributes> type("CWeaponAttributes",".?AVCWeaponAttributes@Moho@@",nullptr);
    static SerSaveLoadHelper<CWeaponAttributes> data(Load,Save);
}
} // namespace Moho
