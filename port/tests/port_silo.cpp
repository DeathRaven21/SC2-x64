#include "../src/moho/AiSiloBuild.h"
#include "../src/moho/AiAttacker.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitWeapon.h"
#include "../src/moho/WeaponBlueprint.h"
#include "silo_fixture.h"
extern "C" {
#include <lua.h>
}

namespace silo {
using namespace Moho;
struct Spec : ISpec {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Native : IAiAttacker {
    Spec spec;
    ScriptState vm;
    Unit unit;
    RProjectileBlueprint projectile{"p",&spec};
    RWeaponBlueprint bps[4]{{"a",&spec},{"b",&spec},{"c",&spec},{"d",&spec}};
    mutable UnitWeapon weapons[4];
    std::unique_ptr<IAiSiloBuild> owner;
    CAiSiloBuildImpl* silo;
    lua_State* L=vm.Get();
    unsigned WeaponCount() const override { return 4; }
    UnitWeapon* WeaponAt(unsigned i) const override { return &weapons[i]; }
    void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
    void Attach(CScriptObject& object,const char* name) {
        lua_getglobal(L,name);
        Check(object.Attach(LuaObject(L,-1)));
        lua_settop(L,0);
    }
    explicit Native(U i) {
        CScriptObject::Register(L);
        Check(!vm.Run(setup,"@fixture"));
        if (i%9==0) Check(!vm.Run("current.OnNukeArmed=false","@fixture"));
        if (i%5==0) Check(!vm.Run("current.OnSiloBuildEnd=nil","@fixture"));
        // The compact loader checks the catch body independently. Test a
        // failing Lua callback on native only, expecting the same result as nil.
        if (i%5==0) Check(!vm.Run("current.OnSiloBuildEnd=function() missing() end","@fixture"));
        Attach(unit,"current");
        for (unsigned k=0;k<4;++k) {
            Weapon data(i,k);
            auto& b=bps[k];auto& w=weapons[k];
            b.mNukeWeapon=data.nuke;b.mAntiNukeWeapon=data.anti;b.mRequiresAmmo=data.ammo;
            b.mAmmo.mBuildTime=data.seconds;b.mAmmo.mInitialStored=data.initial;b.mAmmo.mMaxStorage=data.capacity;
            w.mBlueprint=&b;w.mEnabled=data.enabled;
            w.mProjectile=data.projectile?&projectile:nullptr;
            Attach(w,names[k]);
        }
        if (i%13) unit.mAttacker=this;
        auto& state=unit.mUnitVariable;
        state.mUnknown20=0x43210000abcddcbauLL;
        state.mUnknown2C[3]=99;
        state.mFlags68[0]=(i&1)==0;
        state.mEconomy[2]={3,4,7};
        owner=CreateAiSiloBuild(unit);
        unit.mSiloBuild=owner.get();
        silo=static_cast<CAiSiloBuildImpl*>(owner.get());
        lua_pushliteral(L,"marker");
    }
    void Cancel() { silo->Cancel(); }
    void Add(int k,int n) { silo->ChangeAmmo(k,n); }
    void Build(int k) { Show(owner->Build(k)); }
    void Refresh(bool present) {
        unit.mAttacker=present?this:nullptr;
        owner->RefreshWeapons();
    }
    void Tick(int blocked) {
        unit.mVariable.mUnknown114=blocked==1;
        unit.mVariable.mUnknown115=blocked==2;
        unit.mUnknown1A1=blocked==3;
        unit.mUnitVariable.mFlags68[3]=blocked==4;
        owner->Tick();
    }
    void Probe() {
        auto& state=unit.mUnitVariable;
        Show(silo->mStage);Show(Bits(silo->mIncrement));Show(Bits(state.mUnknown2C[3]));
        Show(U(state.mUnknown20));Show(U(state.mUnknown20>>32));
        Show(unit.mUnknown9B2+2*unit.mVariable.mUnknown116+4*state.mFlags68[0]);
        unit.mUnknown9B2=unit.mVariable.mUnknown116=false;
        for (int k=0;k<3;++k) {
            auto* w=silo->Weapon(k);
            Check(owner->WeaponBlueprint(k)==(w?w->mBlueprint:nullptr));
            Show(Bits(state.mEconomy[2][k]));
            Show(w ? U(w-weapons+1):0);
            Show(owner->Ammo(k));Show(silo->Capacity(k));
            Show(silo->IsBuilding(k)+2*owner->Full(k)+4*silo->Queued(k));
        }
        Check(lua_gettop(L)==1);
    }
    void Trace() {
        lua_getglobal(L,"result");
        std::puts(lua_tostring(L,-1));lua_pop(L,2);
    }
};
} // namespace silo

int main(int argc,char** argv) {
    return silo::Cases<silo::Native>(argc,argv);
}
