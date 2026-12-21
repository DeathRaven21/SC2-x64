#include "weapon_world.h"
#include "weaponhealth_fixture.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/DamageActions.h"
#include "../src/moho/EntityClass.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/ProjectileLua.h"
#include "../src/moho/SimulationEnums.h"
#include "gpg/Archive.h"

namespace weaponhealth {
struct Side final : SimArmy {
    CArmyStats stats;
    CInfluenceMap influence;
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return &stats; }
    Side() { mInfluenceMap=&influence; }
    void Stats(const char* name) {
        auto* item=stats.Find(name);
        Show(item ? U(item->mValue.load()):0);
    }
};
struct Driver : WeaponWorld {
    ProjectileLuaBindings projectile{groups,sim};
    DamageActionBindings actions{groups,sim};
    Side sides[2];
    Unit victim{&sim};
    Driver() {
        gpg::SER_RunHelpers();
        Bind();
        Check(ProjectileMethods().Get(L).Push());lua_setglobal(L,"projectile_methods");
        Check(UnitMethods().Get(L).Push());lua_setglobal(L,"unit_methods");
        Check(!vm.Run(script,"@contact"));
        for (unsigned i=0;i<2;++i) {
            auto& u=i ? victim:owner;
            sides[i].mConstant.mIndex=i;
            sim.mArmies[i]=sides+i;
            u.mArmy=sides+i;
            u.mConstant.mEntity={11+i};
            u.mConstant.mBlueprint=&unit;
            lua_getglobal(L,i?"victim":"source");
            Check(u.CScriptObject::Attach(LuaObject(L,-1)));
            lua_pop(L,1);
        }
        unit.mGeneral.mExperienceType=RULEUET_Direct;
        victim.mUnknown1D8=COLLISIONTEST_Unit;
        victim.mSpatial=std::make_unique<EntitySpatialState>();
        victim.mSpatial->entry=std::make_unique<SpatialEntry>(grid,0x100,&victim);
        w.mProjectile=&shot;
    }
    void Step(const Sample& v) {
        Battle q(v);
        Configure(q.settings);
        auto& state=*victim.mSpatial;
        state.collision=std::make_unique<DColPrimSphere>(gpg::Sphere{q.center,.75f},Vec{});
        state.bounds={q.center-q.delta,q.center+q.delta};
        state.entry->Update(state.bounds);
        victim.mUnknown2B4=!q.gated;
        auto& life=victim.mVariable;
        life.mTransform28={{1,0,0,0},q.center};
        life.mLayer=q.air ? LAYER_Air:LAYER_Land;
        life.mUnknown1C[0]=q.health;life.mUnknown1C[1]=120;
        life.mUnknown115=life.mUnknown116=victim.mUnknown9B1=false;
        victim.mUnitVariable.mUnknown20=0;
        victim.mUnitVariable.mUnknown04[1]=q.protectedUnit;
        victim.GetAttributes().mValues[25]=q.scale;
        owner.mPendingCoords=owner.mVariable.mTransform28=owner.mVariable.mTransform44={{1,0,0,0},q.launch};
        w.mTarget=SCommandTarget(q.center);
        w.mAttributes.mDamage=q.amount;
        Check(!vm.Run("ready()","@ready"));
        Tick();
        Check(service.ActiveCount()==1 && !sim.mDirty.Empty());
        auto* p=static_cast<Entity::DirtyLink*>(sim.mDirty.mPrev)->entity->AsProjectile();
        Check(p && p->Launcher()==&owner && p->mDamage==q.amount);
        auto id=p->mConstant.mEntity;
        Check(db.Find(id)==p);
        Show(id.value);
        bool pending=false;
        for (U t=0;t<14;++t) {
            sim.mTick=int(v.tick+t);
            sim.mStage958.Tick();
            Show(U(p->mLastTick));Show(Bits(p->mImpactTime));Show(U(p->mImpactKind));
            Poses(&p->mPendingCoords.position,3);
            p->ApplyPending();
            if (pending) break;
            pending=p->mImpactTime>=0;
        }
        Show(Bits(life.mUnknown1C[0]));Show(victim.IsDead());Show(!victim.mDirty.Empty());
        sides[0].Stats("DamageStats_TotalDamageDealt");
        sides[1].Stats("DamageStats_TotalDamageReceived");
        sides[1].Stats("Units_Killed");
        lua_getglobal(L,"result");
        std::printf("[%s]",lua_tostring(L,-1));lua_pop(L,1);
        Check(pending && !vm.Run(q.Verify().c_str(),"@verify"));
        Check(life.mUnknown1C[0]==q.Remaining() && victim.IsDead()==(q.Remaining()==0));
        Check(service.Retire(*p));db.Update();sim.mStage958.Tick();
        victim.mDirty.Unlink();
        Check(!db.Find(id) && sim.mDirty.Empty() && !service.ActiveCount() && !lua_gettop(L));
    }
};
} // namespace weaponhealth
int main(int argc,char** argv) { return projlaunch::Cases<weaponhealth::Driver>(argc,argv); }