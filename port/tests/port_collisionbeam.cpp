#include "projectile_world.h"
#include "collisionbeam_fixture.h"
#include "../src/moho/CollisionBeam.h"
#include "../src/moho/CollisionBeamLua.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/RuntimeEffect.h"
#include "../src/moho/BlueprintType.h"
#include "../src/moho/UnitWeapon.h"
#include "../src/moho/WeaponBlueprint.h"
#include "../src/moho/WeaponBeam.h"
#include "../src/moho/LuaCallObserver.h"

namespace projlaunch {
struct Effect final : IEffect {
    explicit Effect(U id) : id(id) {}
    U id;
    void SetParameter(unsigned slot,float value) override { Show(id);Show(slot);Show(Bits(value)); }
};
struct Manager final : IEffectManager {
    IEffect* CreateAttached(Entity&,int,const char*,int,bool) override { std::abort(); }
    IEffect* CreateDetached(Entity&,int,const char*,int,bool) override { std::abort(); }
    void Destroy(IEffect& fx) override { Show(static_cast<Effect&>(fx).id); }
};
struct Native final : NativeWorld {
    LuaInitGroups groups;
    EntityLuaBindings entities{groups};
    CollisionBeamBindings methods{groups};
    RWeaponBlueprint blueprint{"weapon",&spec};
    UnitWeapon weapon;
    Unit targets[2];
    Effect primary{1},replacement{2};
    Manager effects;
    SimSpawnService spawn;
    void Step(const BeamPlan& d) {
        if (!d.index) for (auto* f=groups.sim.First();f;f=f->Next())
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        groups.core.Apply(L);
        lua_settop(L,0);
        groups.sim.Apply(L);
        lua_settop(L,0);
        Unit::RegisterReflection();
        RegisterRuntimeEffects();
        static BlueprintType<Effect> type("TestEffect",".?AVTestEffect@projlaunch@@",
            [](auto& t){ t.template Base<IEffect>(); });
        gpg::SER_RunHelpers();
        Check(!vm.Run(beamSetup,"@beam"));
        lua_getglobal(L,"primary");
        Check(primary.CScriptObject::Attach(LuaObject(L,-1)));
        lua_getglobal(L,"replacement");
        Check(replacement.CScriptObject::Attach(LuaObject(L,-1)));
        sim.mEffects=&effects;
        lua_getglobal(L,"weapon");
        Check(weapon.CScriptObject::Attach(LuaObject(L,-1)));
        lua_getglobal(L,"unit");
        Check(owner.CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        sim.mSpawn=&spawn;
        unit.mSizeY=0;  // The original fixture uses a zeroed blueprint for this launcher.
        owner.mArmy=teams;
        owner.mVariable.mTransform28={{d.rotation[0],d.rotation[1],d.rotation[2],d.rotation[3]},
                                      {d.origin[0],d.origin[1],d.origin[2]}};
        owner.mPendingCoords=VTransform::Load(owner.mVariable.mTransform28);
        stream=CRandomStream(d.seed);
        weapon.mSim=&sim;
        weapon.mUnit=&owner;
        weapon.mBlueprint=&blueprint;
        blueprint.mMaximumBeamLength=d.maximum;
        weapon.mAttributes.SetMaxRadius(d.range);
        if (d.Obstacles()) {
            blueprint.mBeamPenetrates=d.Penetrate();
            blueprint.mCollideFriendly=true;
            for (U i=0;i<2;++i) {
                Unit& e=targets[i];
                lua_getglobal(L,i?"second":"first");
                Check(e.CScriptObject::Attach(LuaObject(L,-1)));
                lua_pop(L,1);
                auto sphere=d.Body(i);
                gpg::Vector3 r{sphere.radius,sphere.radius,sphere.radius};
                e.mUnknown1D8=2;
                e.mVariable.mLayer=LAYER_Land;
                e.mVariable.mTransform28.position=sphere.center;
                e.mSpatial=std::make_unique<EntitySpatialState>();
                auto& state=*e.mSpatial;
                state.entry=std::make_unique<SpatialEntry>(grid,0x100,&e);
                state.collision=std::make_unique<DColPrimSphere>(sphere,gpg::Vector3{});
                state.bounds={sphere.center-r,sphere.center+r};
                state.entry->Update(state.bounds);
            }
        }
        Check(!vm.Run(d.script.c_str(),"@create"));
        lua_getglobal(L,"beam");
        auto& b=*dynamic_cast<CollisionBeam*>(Entity::Require(L,-1));
        lua_pop(L,1);
        Check(b.mWeapon.Get()==&weapon && b.mParent.Get()==&owner);
        Show(b.mConstant.mEntity.value);
        Show(b.mParentBone);Show(b.mBone);
        Show(b.mInterval);Show(b.mTicks);Show(b.mHitsPerCheck);Show(b.mSpread);
        Show(b.mEnabled);Show(b.mMonitoring);
        b.mVariable.mTransform28=owner.mVariable.mTransform28;
        b.mLength=d.range;
        for (int bone:{-2,-1,0,1,2}) {
            VTransform world=b.WorldPose(bone),local=b.LocalPose(bone);
            Poses(&world,7);Poses(&local,7);
        }
        for (int i=0;i<8;++i) {
            Show(b.Update());
            Show(b.mTicks);Show(Bits(b.mLength));
        }
        {
            Check(!vm.Run(d.probe,"@probe"));
            std::vector<BeamHit> hits;
            for (float spread:{0.f,float(d.index%4)+.25f,0.f}) {
                TraceWeaponBeam(weapon,hits,owner.mVariable.mTransform28.position,{0,0,1},spread);
                Show(U(hits.size()));
                Show(U(hits.capacity()));
            }
            for (const auto& hit:hits) {
                Show(hit.kind);
                auto* entity=hit.entity.Get();
                Show(!entity?0:entity==&targets[0]?1:2);
                Poses(&hit.position,3);Show(Bits(hit.length));
                Poses(&hit.segment,7);
            }
        }
        if (d.index==2) {
            struct Observer final : LuaCallObserver {
                bool failed=false;
                void OnError(const char* method,const char* reason) noexcept override {
                    failed=!std::strcmp(method,"OnCollisionCheckWeapon") && std::strstr(reason,"probe failed");
                }
            } observer;
            Check(!vm.Run("first.OnCollisionCheckWeapon=function() error('probe failed') end "
                          "second.OnCollisionCheckWeapon=first.OnCollisionCheckWeapon","@failed"));
            auto* head=targets[1].Entity::mWeakHead;
            std::vector<BeamHit> hits;
            TraceWeaponBeam(weapon,hits,owner.mVariable.mTransform28.position,{0,0,1},0);
            Check(observer.failed && hits.size()==1 && !hits[0].entity.Get());
            Check(targets[1].Entity::mWeakHead==head && !lua_gettop(L));
        }
        Show(stream.mTwister.mIndex);
        lua_getglobal(L,"result");
        std::printf(" [%s]",lua_tostring(L,-1));
        lua_pop(L,1);
        Check(lua_gettop(L)==0 && CollisionBeam::InstanceCount()==1);
        auto* fx=static_cast<Effect*>(b.mEmitter.Get());
        Show(fx?fx->id:0);
        Check(spawn.Retire(b));
        Check(!b.mEmitter.Get() && db.Find(b.mConstant.mEntity)==&b);
        db.Update();
        sim.mStage958.Tick();
        Check(!CollisionBeam::InstanceCount() && sim.mDirty.Empty());
    }
};
} // namespace projlaunch

int main(int argc,char** argv) {
    return projlaunch::BeamCases<projlaunch::Native>(argc,argv);
}
