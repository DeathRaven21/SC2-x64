#include "projectile_world.h"
#include "projtrack_fixture.h"

namespace projlaunch {
struct Native : NativeWorld {
    Projectile p;
    Native() {
        Check(!vm.Run(callbacks,"@projectile"));
        lua_getglobal(L,"projectile");
        Check(p.CScriptObject::Attach(LuaObject(L,-1)));
        lua_pop(L,1);
        p.mSim=&sim;
        p.mAttributes.mBlueprint=&shot;
    }
    void Step(const Sample& s) {
        Configure(s);
        Guidance v(s);
        auto vec=[](const float* a) {return gpg::Vector3{a[0],a[1],a[2]};};
        auto axis=vec(v.axis),spin=vec(v.spin);
        draw::Rotation q{1,0,0,0};
        Projectile::TurnTowards(q,axis,v.rate*.0017453292f);
        Poses(&q,4);
        auto a=Projectile::ProjectVelocity(axis,spin),b=Projectile::RedirectRotation(axis,spin);
        Poses(&a,3);Poses(&b,3);
        p.mVelocity=spin;p.mZigZag=vec(s.gravity);p.mTargetPosition=vec(s.prev);
        p.mTarget.mPosition=vec(v.goal);
        p.mTarget.mType=v.kind;
        p.mTarget.mEntity.Set(v.kind==1?&target:nullptr);
        target.mVariable.mTransform28.position=vec(v.goal);
        target.mVariable.mTransform44.position=vec(s.prev);
        p.mMaxSpeed=v.max;p.mTurnRate=v.rate;p.mNextZigZag=int(v.next);
        p.mAttributes.mMaxZigZag=v.alternate?-1.f:v.extent;
        p.mAttributes.mZigZagFrequency=v.alternate?-1.f:v.seconds;
        shot.mPhysics.mMaxZigZag=v.extent;shot.mPhysics.mZigZagFrequency=v.seconds;
        p.mUnderwater=v.underwater;p.mLeadTarget=v.lead;
        p.mStayUnderwater=v.stay;p.mTrackTarget=v.tracking;p.mGroundTarget=v.ground;
        p.mVelocityAlign=v.align;
        VTransform pose{{v.pose[0],v.pose[1],v.pose[2],v.pose[3]},vec(v.pose+4)};
        Check(!vm.Run("result=''","@clear"));
        p.Track(pose);
        Poses(&pose,7);Poses(&p.mVelocity,3);Poses(&p.mZigZag,3);Poses(&p.mTargetPosition,3);
        Show(U(p.mNextZigZag));Show(p.mTrackTarget);Show(stream.mTwister.mIndex);
        lua_getglobal(L,"result");std::printf(" [%s]",lua_tostring(L,-1));lua_pop(L,1);
    }
};
} // namespace projlaunch
int main(int argc,char** argv) { return projlaunch::Cases<projlaunch::Native>(argc,argv); }