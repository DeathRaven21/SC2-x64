#include "unitfire_native.h"
#include "shieldlua_fixture.h"
#include "../src/moho/ShieldLua.h"
#include "../src/moho/Shield.h"

namespace shieldlua {
struct Native : unitfire::Driver {
    LuaInitGroups shieldGroups;
    ShieldLuaBindings fields{shieldGroups,sim};
    Native() {
        gpg::SER_RunHelpers();
        shieldGroups.sim.Apply(L);lua_settop(L,0);
        Check(!vm.Run(callbacks,"@shieldlua"));
    }
    void Trace(Shield& s,Unit& victim) {
        Check(s.mParent.Get()==&victim && s.mOwner.Get()==&victim);
        Show(s.mConstant.mEntity.value);
        Show(s.mActive);Show(s.mHasPanels);Show(s.mRestoreOldHealth);
        Show(s.mShape);Show(s.mReactivateTick);Show(U(s.mPanels.size()));
        Show(s.mSpatial && s.mSpatial->collision);
        for (auto& panel:s.mPanels) {
            Show(panel.mMesh!=nullptr);Show(panel.mActive);Show(panel.mTick);Show(panel.mOrnament);
        }
        for (float x:s.mVariable.mUnknown1C) Show(Raw(x));
        auto v=s.mAttachOffset.position;
        for (auto x:{s.mReflectChance,s.mDamageAbsorb,s.mVariable.mUnknown0C.x,v.x,v.y,v.z,
                     s.mSize.x,s.mSize.y,s.mSize.z,victim.mUnitVariable.mUnknown2C[1]}) Show(Raw(x));
    }
    void Test(const Sample&) {
        Battle([&](auto,Unit* victim) {
            Check(victim->Table().Push());lua_setglobal(L,"protected_unit");
            if (vm.Run(("prepare("+std::to_string(index)+")").c_str(),"@prepare")) {
                std::fprintf(stderr,"prepare: %s\n",lua_tostring(L,-1));
                Check(false);
            }
            Check(sim.mShields.size()==1 && service.ActiveCount()==3);
            Trace(*static_cast<Shield*>(sim.mShields.front()),*victim);
        },[&](auto,Unit* victim,Projectile* p,const unitfire::Shot& q) {
            Check(p && sim.mShields.size()==1 && service.ActiveCount()==4);
            auto* field=static_cast<Shield*>(sim.mShields.front());
            Trace(*field,*victim);
            Show(field->mSeen.Contains(p));
            Check(service.Retire(*field));db.Update();
            Check(sim.mShields.empty() && !Shield::InstanceCount());
            Check(!vm.Run("local probe=moho.shield_methods.Activate;assert(not pcall(probe,{}));"
                          "assert(not pcall(probe,protected_unit));assert(not pcall(probe,field))","@expired"));
            return Expected(q);
        });
    }
};
} // namespace shieldlua
int main(int argc,char** argv) { return unitspawn::Cases<shieldlua::Native>(argc,argv); }
