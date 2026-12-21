#include "../src/moho/AiAttacker.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/UnitWeapon.h"
#include "../src/moho/WeaponBlueprint.h"
#include "weaponmelee_fixture.h"

namespace weaponmelee {
using namespace Moho;
struct Attacker : IAiAttacker {
    bool melee=false;
    void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
    unsigned WeaponCount() const override { std::abort(); }
    UnitWeapon* WeaponAt(unsigned) const override { std::abort(); }
    bool UsesMeleeRange() const override { return melee; }
};
struct Native {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    RUnitBlueprint a{"source",&spec},b{"target",&spec};
    RWeaponBlueprint bp{"weapon",&spec};
    Unit shooter,victim;
    CUnitMotion motion{victim};
    Entity plain;
    Attacker attacker;
    UnitWeapon weapon;
    Native() {
        shooter.mConstant.mBlueprint=&a;
        shooter.mAttacker=&attacker;
        bp.mHeadingArcRange=180;
        weapon.InitializeAim(shooter,bp,nullptr,0);
        weapon.mAttributes.SetMinRadius(1);
        weapon.mAttributes.SetMaxRadius(4);
        weapon.mAttributes.mMaxHeightDiff=4;
        for (auto* e:{&plain,static_cast<Entity*>(&victim)}) {
            e->mConstant.mBlueprint=&b;
            e->mSpatial=std::make_unique<EntitySpatialState>();
        }
    }
    void Prepare(const Sample& d) {
        auto fill=[&](RUnitBlueprint& bp,int i) {
            auto set=[](SFootprint& f,Size s){ f.mSizeX=s.x;f.mSizeZ=s.z; };
            set(bp.mFootprint,d.main[i]);set(bp.mAltFootprint,d.alt[i]);
        };
        fill(a,0);fill(b,1);
        shooter.mVariable.mTransform28.position=d.from;
        shooter.mVariable.mUnknown117=d.useAlt[0];
        victim.mUnitMotion=d.motion ? &motion : nullptr;
        draw::Box3f box{d.to,{{1,0,0},{0,1,0},{0,0,1}},
                        {d.sphere.radius,1,d.sphere.radius+.25f}};
        for (auto* e:{&plain,static_cast<Entity*>(&victim)}) {
            auto& shape=e->mSpatial->collision;
            if (d.shape==0) shape.reset();
            if (d.shape==1) shape=std::make_unique<DColPrimSphere>(d.sphere,Vector3{});
            if (d.shape==2) shape=std::make_unique<DColPrimBox>(box,Vector3{});
            e->mVariable.mTransform28.position=d.to;
            e->mVariable.mUnknown117=d.useAlt[1];
        }
    }
    Entity* Pick(bool unit) { return unit ? static_cast<Entity*>(&victim):&plain; }
    void Melee(bool unit,float d) {
        auto* e=Pick(unit);
        Print(weapon.MeleeRangeCheck(*e,&d));Print(d);
        Print(weapon.RangeCheck(static_cast<Entity*>(nullptr)));
    }
    void Test(bool unit,bool mode,float d) {
        attacker.melee=mode;
        Entity* e=Pick(unit);
        Print(weapon.RangeCheck(e));
        CAiTarget t;
        t.mType=unit ? STITARGET_Entity:STITARGET_Position;
        if (unit) t.mEntity.Set(e);
        t.mPosition=e->mVariable.mTransform28.position;
        Print(weapon.RangeCheck(t));Print(weapon.RangeCheck(t,&d));Print(d);
    }
};
} // namespace weaponmelee
int main(int argc,char** argv) { return weaponmelee::Cases<weaponmelee::Native>(argc,argv); }
