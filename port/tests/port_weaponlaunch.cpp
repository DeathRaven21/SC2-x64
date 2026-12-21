#include "projectile_world.h"
#include "weaponlaunch_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/WeaponBlueprint.h"

namespace projlaunch {
struct Service final : SimSpawnService {
    Unit* ConstructUnit(const SUnitCreationData&) override { std::abort(); }
};
struct Native : NativeWorld {
    Service service;
    RWeaponBlueprint blueprint{"weapon",&spec};
    UnitWeapon w;
    CAiAttackerImpl attacker;
    CAcquireTargetTask* listener;
    Native() {
        sim.mSpawn=&service;
        attacker.mUnit=&owner;
        listener=attacker.mTargetTasks.emplace_back(std::make_unique<CAcquireTargetTask>()).get();
        listener->mWeapon=&w;
        w.mAttacker=&attacker;w.mSim=&sim;w.mBlueprint=&blueprint;w.mUnit=&owner;
    }
    void Step(const Sample& v) {
        Shot s(v);
        Check(!vm.Run("result=''","@reset"));
        Configure(v);
        owner.mConstant.mEntity={0x1522+v.index};
        owner.mArmy=v.army<2?teams+v.army:nullptr;
        owner.mVariable.mTransform28.position={v.origin[0],v.origin[1],v.origin[2]};
        owner.mVariable.mTransform44.position={v.prev[0],v.prev[1],v.prev[2]};
        owner.mPendingCoords={{v.pose[0],v.pose[1],v.pose[2],v.pose[3]},{v.pose[4],v.pose[5],v.pose[6]}};
        auto pos=gpg::Vector3{v.goal[0],v.goal[1],v.goal[2]};
        target.mVariable.mTransform28.position=pos;
        target.mVariable.mLayer=ELayer(v.layer);
        w.mTarget.mType=v.kind==3?1:int(v.kind);
        w.mTarget.mEntity.Set(v.kind==1?&target:nullptr);
        w.mTarget.mPosition=pos;w.mTarget.mMobile=v.mobile;
        w.mAimDirection=s.invalid?InvalidVector3f():gpg::Vector3{v.gravity[0],v.gravity[1],v.gravity[2]};
        w.mAimSpeed=s.speed;w.mFiringRandomness=s.spread;
        w.mAttributes.mDamage=v.damage;w.mAttributes.mDamageRadius=v.radius;
        w.mAttributes.mDamageType=v.type;w.mHasFiringSolution=s.fixed;
        auto& b=blueprint;
        b.mMaxRadius=s.limit;b.mMuzzleVelocity=s.muzzle;b.mMuzzleVelocityRandom=s.randomness;
        b.mMuzzleVelocityReduceDistance=s.reduce;b.mProjectileLifetime=s.lifetime;
        b.mProjectileLifetimeUsesMultiplier=s.multiplier;b.mCollideFriendly=v.friendly;
        b.mReTargetOnMiss=s.listen;b.mUseFiringSolutionInsteadOfAimBone=s.aim;b.mSalvoSize=s.salvo;

        w.mProjectile=nullptr;
        Check(!w.CreateProjectileAtBone(s.bone) && !service.ActiveCount());
        w.mProjectile=&shot;
        auto& p=*w.CreateProjectileAtBone(s.bone);
        auto id=p.mConstant.mEntity;
        Check(db.Find(id)==&p && p.mArmy==owner.mArmy && service.ActiveCount()==1);
        Check(p.mDamageType==v.type && p.mAttributes.mBlueprint==&shot);
        auto* bound=p.ManyToOneBroadcaster<EProjectileImpactEvent>::Get();
        Check(!bound || bound==listener);
        Show(bool(bound));
        Poses(&p.mPendingCoords,7);
        Show(U(lua_gettop(L)));lua_settop(L,0);
        lua_getglobal(L,"result");std::printf("[%s]",lua_tostring(L,-1));lua_pop(L,1);
        Show(id.value);Show(p.mVariable.mLayer);Show(p.mUnknown1A1);Show(bool(p.mThread));
        Show(U(sim.mDestroyed.size()));
        for (auto& vec:{p.mGravity,p.mPendingVelocity,p.mImpactPosition,p.mTargetPosition,
                       p.mRotationalVelocity,p.mScaleVelocity,p.mVelocity,p.mZigZag}) Poses(&vec,3);
        for (auto value:{p.mBounceVelDamp,p.mImpactTime,p.mDamage,p.mDamageRadius,p.mAcceleration,
                         p.mAssignedDamage,p.mMaxSpeed,p.mTurnRate}) Show(Bits(value));
        Show(U(p.mExpirationTick));Show(p.mCollideFriendly);Show(p.mTarget.mType);Show(!!p.mTarget.mEntity.Get());
        Show(U(stream.mTwister.mIndex));Show(stream.mHasSpare);Show(Bits(stream.mSpare));
        Check(service.Retire(p) && sim.mDestroyed.empty());
        db.Update();
        sim.mStage958.Tick();
        Check(!db.Find(id) && sim.mDirty.Empty());
    }
};
} // namespace projlaunch
int main(int argc,char** argv) { return projlaunch::Cases<projlaunch::Native>(argc,argv); }