#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CommandCosts.h"
#include "../src/moho/Projectile.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/WeaponBlueprint.h"
#include "weaponintercept_fixture.h"

namespace intercept {
using namespace Moho;
struct Spec : ISpec {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Silo : IAiSiloBuild {
    int Ammo(int slot) override { if (slot) std::abort();return 0; }
    bool Full(int) override { std::abort(); }
    const RWeaponBlueprint* WeaponBlueprint(int) override { std::abort(); }
};
struct Native {
    Spec spec;
    RWeaponBlueprint bp{"interceptor",&spec};
    RProjectileBlueprint body{"target",&spec};
    Army army,foes[3];
    Silo silo;
    SpatialDB db{64,64};
    STIMap map{64,64};
    gpg::BitArray2D mask{64,64};
    BuildOccupancy space{map,mask,mask,&db};
    Sim sim;
    Unit owner{&sim};
    CAiAttackerImpl a;
    UnitWeapon w;
    Entity plain;
    Projectile items[count];
    std::unique_ptr<SpatialEntry> entries[count];
    Native() {
        sim.mMap=&map;sim.mOccupancy=&space;
        owner.mArmy=&army;owner.mSiloBuild=&silo;owner.mAttacker=&a;
        owner.mVariable.mTransform28.position={32,0,32};a.mUnit=&owner;
        army.mVariable.mSets[ALLIANCE_Enemy].Add(1);
        for (U i=0;i<3;++i) foes[i].mConstant.mIndex=i;
        w.InitializeAim(owner,bp,nullptr,0);w.mAttributes.mMaxHeightDiff=50;
        for (U i=0;i<count;++i) {
            Entity* e=i?&items[i]:&plain;
            e->mConstant.mBlueprint=&body;
            if (e->AsProjectile()!=(i?&items[i]:nullptr)) std::abort();
            entries[i]=std::make_unique<SpatialEntry>(db,i==count-1?0x100:0x400,e);
        }
    }
    void Prepare(const Sample& s) {
        map.SetWater(s.water,0);
        owner.mAttacker=s.stop==1?nullptr:&a;bp.mRequiresAmmo=s.stop==2;
        owner.mUnitVariable.mUnknown04[2]=s.stop==3;
        owner.mUnitVariable.mUnknown20=s.stop==4?1LL<<13:s.stop==5?1LL<<47:s.stop==6?1LL<<48:0;
        bp.mMarkProjectileTargets=s.mark;bp.mTrackingRadius=s.tracking;
        w.mFlags7C=s.flags;w.mAttributes.mDamage=s.damage;
        w.mAttributes.SetMinRadius(s.min);w.mAttributes.SetMaxRadius(s.max);
        for (U i=0;i<count;++i) {
            auto* e=entries[i]->Owner();const auto& t=s.t[i];
            e->mArmy=&foes[t.army];e->mVariable.mLayer=ELayer(t.layer);e->mVariable.mUnknown115=t.dead;
            items[i].mAssignedDamage=t.damage;e->mVariable.mUnknown1C[1]=t.max;
            auto p=e->mVariable.mTransform28.position=gpg::Vector3{t.p.x,t.p.y,t.p.z};
            gpg::Vector3 extent{.25f,.25f,.25f};
            entries[i]->Update({p-extent,p+extent});
        }
    }
    void Choose() {
        auto* p=a.ChooseProjectile(w);
        Print(p ? U(p-items):count);
        if (p) Print(p->mAssignedDamage);
    }
};
} // namespace intercept
int main(int argc,char** argv) { return intercept::Cases<intercept::Native>(argc,argv); }