#include "projectile_world.h"
#include "../src/moho/WarpLua.h"
#include "projmethods_fixture.h"
#include "../src/moho/ProjectileLua.h"
#include "../src/moho/EntityClass.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/SimSpawn.h"

namespace projmethods {
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    RProjectileBlueprint* FindProjectile(const RResId& id) override {
        return id.mName=="shot" ? bp:nullptr;
    }
    RProjectileBlueprint* bp=nullptr;
};
struct Driver : NativeWorld {
    Rules rules;
    LuaInitGroups groups;
    ProjectileLuaBindings methods{groups,sim};
    WarpLuaBindings warp{groups};
    SimSpawnService service;
    Driver() {
        gpg::SER_RunHelpers();
        sim.mRules=&rules;rules.bp=&shot;
        sim.mSpawn=&service;
        for (auto* f=groups.sim.First();f;f=f->Next())
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        groups.sim.Apply(L);
        lua_settop(L,0);
        Check(ProjectileMethods().Get(L).Push());lua_setglobal(L,"methods");
        Check(EntityMethods().Get(L).Push());lua_setglobal(L,"entities");
        Check(!vm.Run(setup,"@methods"));
        auto attach=[&](Entity& e,const char* name) {
            lua_getglobal(L,name);
            Check(e.CScriptObject::Attach(LuaObject(L,-1)));
            lua_pop(L,1);
        };
        parent.mSim=&sim;parent.mConstant.mBlueprint=&shot;
        attach(parent,"shot");attach(launcher,"source");attach(target,"target");
        { Projectile other;attach(other,"expired"); }
        Check(!vm.Run("assert(not pcall(methods.GetLauncher,{}))\n"
                      "assert(not pcall(methods.GetLauncher,expired))","@expired"));
    }
    void Step(Sample v) {
        LaunchRanges(v);
        v.follow=false;Configure(v);
        auto& p=parent;
        p.mArmy=v.army<2?teams+v.army:nullptr;
        p.mConstant.mEntity={0x1522+v.index};
        p.mVariable.mTransform28={{v.pose[0],v.pose[1],v.pose[2],v.pose[3]},{v.pose[4],v.pose[5],v.pose[6]}};
        shot.mSizeY=0; // The raw x86 blueprint leaves the collision center at zero.
        launcher.mConstant.mBlueprint=&shot;
        launcher.mArmy=p.mArmy;
        launcher.mVariable.mTransform28=launcher.mPendingCoords=p.mVariable.mTransform28;
        auto& physics=shot.mPhysics;
        physics.mPositionX=v.attrs[12];physics.mPositionY=v.attrs[13];physics.mPositionZ=v.attrs[14];
        physics.mPositionXRange=v.attrs[15];physics.mPositionYRange=v.attrs[16];physics.mPositionZRange=v.attrs[17];
        physics.mDirectionX=v.attrs[18];physics.mDirectionY=v.attrs[19];physics.mDirectionZ=v.attrs[20];
        physics.mDirectionXRange=v.attrs[21];physics.mDirectionYRange=v.attrs[22];physics.mDirectionZRange=v.attrs[23];
        p.mVariable.mTransform44.position={v.prev[0],v.prev[1],v.prev[2]};
        p.mVariable.mUnknown60=.25f;
        p.mGravity={7,11,8};
        p.mVelocity={v.origin[0],v.origin[1],v.origin[2]};
        p.mDamage=v.damage;p.mDamageRadius=v.radius;p.mDamageType=v.type;
        p.mLauncher.Set(v.launcher?&launcher:nullptr);
        p.mTarget.mType=v.kind==3?1:v.kind;
        p.mTarget.mEntity.Set(v.kind==1?&target:nullptr);
        p.mTarget.mBone=-1;p.mTarget.mMobile=v.mobile;
        target.mVariable.mTransform28.position=p.mTarget.mPosition={v.goal[0],v.goal[1],v.goal[2]};
        p.mTrackTarget=v.flags[6];
        for (float seconds:{0.f,.05f,.15f,-.25f,-.35f,1.e9f,v.damage}) {
            p.SetLifetime(seconds);
            Show(U(p.mExpirationTick));
        }
        if (vm.Run(Command(v.index).c_str(),"@case")) {
            std::fprintf(stderr,"i=%u %s\n",v.index,lua_tostring(L,-1));std::abort();
        }
        Check(!lua_gettop(L));
        lua_getglobal(L,"result");std::printf("[%s]",lua_tostring(L,-1));lua_pop(L,1);
        for (auto& vec:{p.mGravity,p.mRotationalVelocity,p.mScaleVelocity,p.mVelocity}) Poses(&vec,3);
        for (float f:{p.mDamage,p.mDamageRadius,p.mAcceleration,p.mMaxSpeed,p.mTurnRate}) Show(Bits(f));
        Show(U(p.mExpirationTick));Poses(&p.mAttributes.mMaxZigZag,4);
        U flags=0,j=0;
        for (bool b:{p.mCollideFriendly,p.mCollideProjectile,p.mDestroyOnWater,p.mCollideSurface,
                     p.mCollideEntity,p.mUnderwater,p.mLeadTarget,p.mHasPendingVelocity,
                     p.mStayUnderwater,p.mStayUpright,p.mTrackTarget,p.mGroundTarget,p.mVelocityAlign})
            flags|=U(b)<<j++;
        Show(flags);Show(p.mTarget.mType);Show(!!p.mTarget.mEntity.Get());Poses(&p.mTarget.mPosition,3);
        Show(U(p.mTarget.mBone));Show(p.mTarget.mMobile);
        Show(U(stream.mTwister.mIndex));
        {
            Check(service.ActiveCount()==1 && !sim.mDirty.Empty());
            auto* child=static_cast<Entity::DirtyLink*>(sim.mDirty.mPrev)->entity->AsProjectile();
            Check(child && child->mAttributes.mBlueprint==&shot && child->mDamageType==(v.index%7==0?v.type:"Normal"));
            auto id=child->mConstant.mEntity;
            Show(id.value);Poses(&child->mPendingCoords,7);Poses(&child->mVelocity,3);
            Show(Bits(child->mDamage));Show(Bits(child->mDamageRadius));Show(child->mCollideFriendly);
            Check(service.Retire(*child));
            db.Update();sim.mStage958.Tick();
            Check(!db.Find(id));
        }
        Check(!service.ActiveCount() && sim.mDirty.Empty());
        Check(!vm.Run(Beam(v.index).c_str(),"@warp"));
        for (auto* pose:{&p.mVariable.mTransform28,&p.mVariable.mTransform44,&p.mPendingCoords})
            Poses(pose,7);
        Poses(&p.mVelocity,3);
        Check(sim.mDirty.mPrev==&p.mDirty && sim.mDirty.mNext==&p.mDirty);
        p.mDirty.Unlink();
    }
};
} // namespace projmethods
int main(int argc,char** argv) { return projlaunch::Cases<projmethods::Driver>(argc,argv); }