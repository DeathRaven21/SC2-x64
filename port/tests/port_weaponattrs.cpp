#include "../src/moho/WeaponAttributes.h"
#include "../src/moho/WeaponBlueprint.h"
#include "blueprint_types.h"
#include "weaponattrs_fixture.h"

namespace weaponattrs {
using namespace Moho;
using namespace gpg;
struct Spec final : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Native {
    static inline RType* type=nullptr;
    Spec spec;
    RWeaponBlueprint bp{"test",&spec};
    CWeaponAttributes w;
    static void Setup() {
        CWeaponAttributes::RegisterReflection();
        SER_RunHelpers();
        type=bptest::Describe<CWeaponAttributes>();
    }
    static void Done() {}
    void Trace() {
        floats::Print(U(w.mBlueprint==&bp));
        float f[]={w.mCriticalChance,w.mCriticalDamageMultiplier,w.mDamage,w.mDamageRadius,
                   w.mFiringTolerance,w.mRateOfFire,w.mMinRadius,w.mMaxRadius,w.mMinRadiusSq,w.mMaxRadiusSq,
                   w.mMaxHeightDiff,w.mRequiresEnergy,w.mRequiresMass,w.mStunChance,w.mStunDuration,
                   w.mOffset.x,w.mOffset.y,w.mOffset.z};
        floats::Print(f);
        std::printf("[%s]",w.DamageType().c_str());
    }
    void Populate(const Data& d) {
        auto& f=d.f;
        if (d.i%3) {
            bp.mCriticalChance=f[0];bp.mCriticalDamageMultiplier=f[1];
            bp.mDamage=f[2];bp.mDamageRadius=f[3];bp.mFiringTolerance=f[4];bp.mRateOfFire=f[5];
            bp.mMinRadius=f[6];bp.mMaxRadius=f[7];bp.mMaxHeightDiff=f[10];
            bp.mRequiresEnergy=f[11];bp.mRequiresMass=f[12];bp.mStunChance=f[13];bp.mStunDuration=f[14];
            bp.mDamageType=d.damage;
            w=CWeaponAttributes(bp);
        }
        Trace();
        w.SetMinRadius(f[15]);w.SetMaxRadius(f[16]);
        w.mFiringTolerance=f[17];w.mRateOfFire=f[18];
        w.mMaxHeightDiff=f[7];w.mDamageRadius=f[1];w.mDamage=f[0];w.mStunChance=f[2];w.mStunDuration=f[3];
        w.mOffset={f[4],f[5],f[6]};
        if (d.i%5==0) { w.mMinRadiusSq=f[8];w.mMaxRadiusSq=f[9]; }
        w.SetDamageType(d.damage);
        Trace();
    }
    void Save(FILE* f,U i) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(REF_MakeDynamic(&bp));
        if (i%2) type->mSerSave(&a,&w,0,nullptr);
        else a.Write(type,&w,nullptr);
        WriteWeaponBlueprint(a,w.mBlueprint,nullptr);
    }
    void Load(FILE* f,U i) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegister(REF_MakeDynamic(&bp));
        w={};
        if (i%2) type->mSerLoad(&a,&w,0,nullptr);
        else a.Read(type,&w,nullptr);
        Check(ReadWeaponBlueprint(a,nullptr)==w.mBlueprint);
        Trace();
    }
};
} // namespace weaponattrs

int main(int argc,char** argv) {
    return weaponattrs::Cases<weaponattrs::Native>(argc,argv,"weaponattrs64.tmp");
}
