#include "projectile_world.h"

namespace projlaunch {
struct Native : NativeWorld {
    void Step(const Sample& v) {
        Check(!vm.Run("result=''","@reset"));
        Configure(v);
        auto pos=gpg::Vector3{v.goal[0],v.goal[1],v.goal[2]};
        owner.mVariable.mTransform28.position=launcher.mVariable.mTransform28.position=
            {v.origin[0],v.origin[1],v.origin[2]};
        owner.mVariable.mTransform44.position=launcher.mVariable.mTransform44.position=
            {v.prev[0],v.prev[1],v.prev[2]};
        target.mVariable.mTransform28.position=pos;
        target.mVariable.mLayer=ELayer(v.layer);
        parent.mLauncher.Set(v.launcher==2?&owner:nullptr);
        Entity* launchers[]{&launcher,&owner,&parent,&parent};
        auto& from=*launchers[v.launcher];
        from.mConstant.mEntity={0x1522+v.index};
        SCommandTarget aim;
        aim.mType=v.kind==3?1:int(v.kind);
        if (v.kind==1) aim.mEntity.Set(&target);
        aim.mPosition=pos;aim.mMobile=v.mobile;
        VTransform pose{{v.pose[0],v.pose[1],v.pose[2],v.pose[3]},{v.pose[4],v.pose[5],v.pose[6]}};
        ProjectileLaunch data{sim,v.army<2?teams+v.army:nullptr,from,pose,v.damage,v.radius,
                              v.type,aim,v.friendly,2};
        Check(!CreateProjectile(nullptr,data));
        auto shotPtr=CreateProjectile(&shot,data);
        auto& p=*shotPtr;
        auto id=p.mConstant.mEntity;
        Check(db.Find(id)==&p && p.mArmy==data.army && p.mSpatial->entry->Flags()==0x400);
        Check(p.mDamageType==v.type && p.mAttributes.mBlueprint==&shot);
        Check(!std::memcmp(&p.mPendingCoords,&pose,28));
        Check(!std::memcmp(&p.mVariable.mTransform28,&pose,28));
        Check(!std::memcmp(&p.mVariable.mTransform44,&pose,28));
        Check(p.mUnknown1A0 && p.mVariable.mUnknown118);
        Check(p.Launcher()==(v.launcher==3?nullptr:v.launcher?static_cast<Entity*>(&owner):&launcher));
        Show(U(lua_gettop(L)));lua_settop(L,0);
        lua_getglobal(L,"result");std::printf("[%s]",lua_tostring(L,-1));lua_pop(L,1);
        Show(id.value);Show(p.mVariable.mLayer);Show(p.mUnknown1A1);Show(bool(p.mThread));
        Show(U(sim.mDestroyed.size()));if (!sim.mDestroyed.empty()) Check(sim.mDestroyed.front()==&p);
        Poses(&p.mVariable.mUnknown0C,3);Poses(p.mVariable.mUnknown1C,2);
        for (auto& vec:{p.mGravity,p.mPendingVelocity,p.mImpactPosition,p.mTargetPosition,
                       p.mRotationalVelocity,p.mScaleVelocity,p.mVelocity,p.mZigZag}) Poses(&vec,3);
        for (auto value:{p.mBounceVelDamp,p.mImpactTime,p.mDamage,p.mDamageRadius,p.mAcceleration,
                         p.mAssignedDamage,p.mMaxSpeed,p.mTurnRate}) Show(Bits(value));
        Show(U(p.mExpirationTick));Show(U(p.mBounces));
        U flags=0,j=0;
        for (bool b:{p.mCollideFriendly,p.mCollideProjectile,p.mDestroyOnWater,p.mCollideSurface,
                     p.mCollideEntity,p.mUnderwater,p.mLeadTarget,p.mHasPendingVelocity,
                     p.mStayUnderwater,p.mStayUpright,p.mTrackTarget,p.mGroundTarget,p.mVelocityAlign})
            flags|=U(b)<<j++;
        Show(flags);Show(p.mTarget.mType);Show(!!p.mTarget.mEntity.Get());Poses(&p.mTarget.mPosition,3);
        Show(U(p.mTarget.mBone));Show(p.mTarget.mMobile);
        Show(U(stream.mTwister.mIndex));Show(stream.mHasSpare);Show(Bits(stream.mSpare));
        if (v.index%13==0) FollowProjectile(sim,{id,from.mConstant.mEntity,v.radius});
        Show(U(sim.mProjectileCameras.size()));
        if (!sim.mProjectileCameras.empty()) {
            auto end=sim.mProjectileCameras.end();
            std::vector<ProjectileCameraFollow> copy(end-1,end);
            Poses(copy.data(),3);
        }
        sim.mDestroyed.clear();
        shotPtr.reset();
        sim.mStage958.Tick();
        Check(!db.Find(id) && sim.mDirty.Empty());
    }
};
} // namespace projlaunch
int main(int argc,char** argv) { return projlaunch::Cases<projlaunch::Native>(argc,argv); }
