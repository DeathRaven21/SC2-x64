#include "ProjectileLua.h"
#include "SimPrecision.h"
#include "SharedRandom.h"
#include "AniLuaInternal.h"
#include "EntityClass.h"
#include "EntityBoneLua.h"
#include "BoundsTree.h"
#include "EntityLua.h"
#include "GameRules.h"
#include "LuaVectorMath.h"
#include "LuaVectors.h"
#include "Orientation.h"
#include "Projectile.h"
#include "SimLuaContext.h"
#include "ProjectileCollision.h"
#include "ProjectileBlueprint.h"
#include "RandomStream.h"
#include "SimSpawn.h"
#include "STIMap.h"
#include <cmath>

namespace Moho {
namespace {
using State=lua_State*;
using Vec=gpg::Vector3;
using ani_lua::Invoke;

Sim& Simulation(State L) { return RequireLuaSimulation(L); }
Projectile& Shot(State L) { return *RequireScriptObject<Projectile>(L,1); }   // 0x7942a0
int Value(State L,const LuaObject& value) {
    if (!value.PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}
int Object(State L,Entity* entity) { return Value(L,entity ? entity->Table():LuaObject{}); }
Vec XYZ(State L) {
    return {LuaArgument(L,2).ToNumber(),LuaArgument(L,3).ToNumber(),LuaArgument(L,4).ToNumber()};
}
int Components(State L,Vec v) {
    lua_pushnumber(L,v.x);lua_pushnumber(L,v.y);lua_pushnumber(L,v.z);
    return 3;
}

int GetLauncher(State L) { return Object(L,Shot(L).Launcher()); }
int GetTrackingTarget(State L) {
    return Object(L,TrackedEntity(Shot(L)));
}
int GetCurrentTargetPosition(State L) {
    auto position=ProjectileTargetPosition(Shot(L));
    return Value(L,HasCoordinates(position) ? SCR_VectorObject(L,position):LuaObject{});
}
int SetNewTarget(State L) {
    auto& p=Shot(L);
    p.SetTarget(SCommandTarget(Entity::Require(L,2)));
    return 0;
}
int SetNewTargetGround(State L) {
    auto& p=Shot(L);
    p.SetTarget(SCommandTarget(SCR_ReadVector3(LuaObject(L,2))));
    return 0;
}

int SetLifetime(State L) {
    auto& p=Shot(L);
    p.SetLifetime(LuaArgument(L,2).ToNumber());
    return Object(L,&p);
}
int SetDamage(State L) {
    lua_settop(L,3);
    auto& p=Shot(L);
    // Both writes target +0x338, even though the help describes radius
    // for the second value. The binary leaves +0x33c untouched.
    for (int i:{2,3}) if (!lua_isnil(L,i)) p.mDamage=LuaArgument(L,i).ToNumber();
    return 0;
}
template<float Projectile::*field>
int Number(State L) {
    auto& p=Shot(L);
    p.*field=LuaArgument(L,2).ToNumber();
    return Object(L,&p);
}
int SetBallisticAcceleration(State L) {
    auto& p=Shot(L);
    switch (lua_gettop(L)) {
    case 1: p.mGravity=Simulation(L).mPhysConstants->mGravity;break;
    case 2: p.mGravity={0,LuaArgument(L,2).ToNumber(),0};break;
    case 4: p.mGravity=XYZ(L);break;
    }
    return Object(L,&p);
}
int GetCurrentSpeed(State L) {
    auto v=Shot(L).GetVelocity();
    auto square=[](double x) { return x*x; };
    auto speed=SimPrecision::Single() ? std::sqrt(v.y*v.y+v.z*v.z+v.x*v.x)
                                      : float(std::sqrt(square(v.y)+square(v.z)+square(v.x)));
    lua_pushnumber(L,speed);
    return 1;
}
int GetVelocity(State L) { return Components(L,Shot(L).GetVelocity()); }
int GetProjectileVelocity(State L) { return Components(L,Shot(L).mVelocity); }
int SetVelocity(State L) {
    auto& p=Shot(L);
    if (lua_gettop(L)==2) {
        auto speed=LuaArgument(L,2).ToNumber();
        draw::Normalize(p.mVelocity);
        p.mVelocity=p.mVelocity*speed;
    } else p.mVelocity=XYZ(L);
    return Object(L,&p);
}
int SetScaleVelocity(State L) {
    auto* p=RequireScriptObject<Projectile>(L,1,true);                         // 0x7943a0
    if (p) {
        if (lua_gettop(L)==2) {
            float speed=LuaArgument(L,2).ToNumber();
            p->mScaleVelocity={speed,speed,speed};
        } else p->mScaleVelocity=XYZ(L);
    }
    return Object(L,p);
}
int SetLocalAngularVelocity(State L) {
    auto& p=Shot(L);
    p.mRotationalVelocity=XYZ(L);
    return Object(L,&p);
}
template<bool Projectile::*field,bool chain=true>
int Flag(State L) {
    auto& p=Shot(L);
    p.*field=LuaArgument(L,2).ToBoolean();
    return chain ? Object(L,&p):0;
}
int SetCollision(State L) {
    auto& p=Shot(L);
    p.mCollideSurface=p.mCollideEntity=LuaArgument(L,2).ToBoolean();
    return Object(L,&p);
}
int GetCollideFriendly(State L) {
    lua_pushboolean(L,Shot(L).mCollideFriendly);
    return 1;
}

int EntityProjectile(State L) {                                               // 0x772a60
    lua_settop(L,8);
    auto& sim=Simulation(L);
    auto& source=*Entity::Require(L,1);
    auto* name=lua_tostring(L,2);
    auto* bp=sim.mRules && name ? sim.mRules->FindProjectile(RResId(name)):nullptr;
    if (!bp) return Object(L,nullptr);
    if (!sim.mSpawn || !sim.mRandom)
        throw LuaRuntimeError("projectile creation requires spawn and random services");
    auto& random=sim.mRandom->mTwister;
    auto vector=[&](int i) {
        return Vec{LuaArgument(L,i).ToNumber(),LuaArgument(L,i+1).ToNumber(),LuaArgument(L,i+2).ToNumber()};
    };
    // The first component decides whether the whole triplet comes from the
    // blueprint. Explicit zeroes must not consume the random stream.
    auto offset=lua_isnil(L,3) ? bp->Position(random) : vector(3);
    auto direction=lua_isnil(L,6) ? bp->Direction(random) : vector(6);
    auto origin=source.WorldPose(-2).position;
    VTransform pose{draw::OrientFromDir(direction),origin+offset};
    SCommandTarget target;
    ProjectileLaunch launch{sim,source.mArmy,source,pose,0,0,"Normal",target,false,1};
    return Object(L,sim.mSpawn->Adopt(CreateProjectile(bp,launch)));
}

int EntityProjectileAtBone(State L) {                                         // 0x773010
    auto& source=*Entity::Require(L,1);
    auto& sim=*source.mSim;
    auto* name=lua_tostring(L,2);
    auto* bp=sim.mRules && name ? sim.mRules->FindProjectile(RResId(name)):nullptr;
    if (!bp) return Object(L,nullptr);
    if (!sim.mSpawn || !sim.mRandom)
        throw LuaRuntimeError("projectile creation requires spawn and random services");
    auto pose=source.WorldPose(LuaBoneIndex(source,LuaArgument(L,3)));
    auto& random=sim.mRandom->mTwister;
    auto direction=bp->Direction(random);
    if (!draw::CompareVectorBytes(direction,{})) {
        auto [w,x,y,z]=pose.rotation;
        direction={(x*z+y*w)*2.f,(z*y-x*w)*2.f,1.f-(y*y+x*x)*2.f};
    }
    // The extra speed draw precedes construction. Launch runs its normal
    // script callbacks and consumes its own random values before this write.
    float speed=float(bp->InitialSpeed(random));
    SCommandTarget target;
    ProjectileLaunch launch{sim,source.mArmy,source,pose,0,0,"Normal",target,false,1};
    auto shot=CreateProjectile(bp,launch);
    if (shot) shot->mVelocity=direction*speed;
    return Object(L,sim.mSpawn->Adopt(std::move(shot)));
}

int CreateChildProjectile(State L) {
    auto& sim=Simulation(L);
    auto& parent=Shot(L);
    auto* name=LuaArgument(L,2).ToString();
    auto* bp=sim.mRules && name ? sim.mRules->FindProjectile(RResId(name)):nullptr;
    if (!bp) return Object(L,nullptr);
    if (!sim.mSpawn) throw LuaRuntimeError("projectile creation requires a spawn service");
    ProjectileLaunch launch{sim,parent.mArmy,parent,parent.mVariable.mTransform28,
                            parent.mDamage,parent.mDamageRadius,parent.mDamageType,        // 0x790c70
                            parent.mTarget,parent.mCollideFriendly,1};
    auto child=CreateProjectile(bp,launch);
    return Object(L,sim.mSpawn->Adopt(std::move(child)));
}

int SetVelocityRandomUpVector(State L) {
    auto* stream=Simulation(L).mRandom;
    if (!stream) throw LuaRuntimeError("projectile velocity requires a simulation random stream");
    auto& random=stream->mTwister;
    // Draws precede the receiver cast. All three components are nonnegative.
    const float x=float(random.Unit());
    const float y=SimPrecision::Single() ? float(RandomRange(random,.05f,1.f))
                                          : float(random.Unit()*.95f+.05f);
    Vec v{x,y,float(random.Unit())};
    auto& p=Shot(L);
    auto* bp=p.GetProjectileBlueprint();
    if (!bp) throw LuaRuntimeError("projectile velocity requires a blueprint");
    draw::SetMagnitude(v,bp->mPhysics.mMaxSpeed);
    p.mVelocity=v;
    return 0;
}

template<float CProjectileAttributes::*field>
int Change(State L) {
    auto& p=Shot(L);
    p.mAttributes.*field=LuaArgument(L,2).ToNumber();
    return 0;
}

const LuaBinding methods[]={
    {"GetLauncher","Get who launched this projectile",
        Invoke<GetLauncher>}, // 0x790d40
    {"GetTrackingTarget","Projectile:GetTrackingTarget()",
        Invoke<GetTrackingTarget>}, // 0x790ea0
    {"GetCurrentTargetPosition","Projectile:GetCurrentTargetPosition()",
        Invoke<GetCurrentTargetPosition>}, // 0x791020
    {"SetNewTarget","Projectile:SetNewTarget( entity )",
        Invoke<SetNewTarget>}, // 0x791220
    {"SetNewTargetGround","Projectile:SetNewTargetGround( location )",
        Invoke<SetNewTargetGround>}, // 0x791410
    {"SetLifetime","Projectile:SetLifetime(seconds)",
        Invoke<SetLifetime>}, // 0x791640
    {"SetDamage","Projectile:SetDamage(amount, radius) -- change how much damage this projectile will do. Either amount or radius can be nil to leave unchanged.",
        Invoke<SetDamage>}, // 0x7917f0
    {"SetMaxSpeed","Projectile:SetMaxSpeed(speed)",
        Invoke<Number<&Projectile::mMaxSpeed>>}, // 0x791a00
    {"SetAcceleration","Projectile:SetAcceleration(accel)",
        Invoke<Number<&Projectile::mAcceleration>>}, // 0x791b80
    {"SetBallisticAcceleration","Wrong number of arguments to Projectile:SetAccelerationVector(), expected 1, 2, or 4 but got %d",
        Invoke<SetBallisticAcceleration>}, // 0x791d00
    {"SetDestroyOnWater","Projectile:SetDestroyOnWater(flag)",
        Invoke<Flag<&Projectile::mDestroyOnWater,false>>}, // 0x791f40
    {"SetTurnRate","Projectile:SetTurnRate(radians_per_second)",
        Invoke<Number<&Projectile::mTurnRate>>}, // 0x792080
    {"GetCurrentSpeed","Projectile:GetCurrentSpeed() -> val",
        Invoke<GetCurrentSpeed>}, // 0x792200
    {"GetVelocity","Projectile:GetVelocity() -> x,y,z",
        Invoke<GetVelocity>}, // 0x792370
    {"GetProjectileVelocity","Projectile:GetProjectileVelocity() -> x,y,z",
        Invoke<GetProjectileVelocity>}, // 0x792500
    {"SetVelocity","Projectile:SetVelocity(speed) or Projectile:SetVelocity(vx,vy,vz)",
        Invoke<SetVelocity>}, // 0x792680
    {"SetScaleVelocity","Projectile:SetScaleVelocity(vs) or Projectile:SetScaleVelocity(vsx, vsy, vsz)",
        Invoke<SetScaleVelocity>}, // 0x792910
    {"SetLocalAngularVelocity","Projectile:SetLocalAngularVelocity(x,y,z)",
        Invoke<SetLocalAngularVelocity>}, // 0x792b00
    {"SetCollision","Projectile:SetCollision(onoff)",
        Invoke<SetCollision>}, // 0x792d00
    {"SetCollideSurface","Projectile:SetCollideSurface(onoff)",
        Invoke<Flag<&Projectile::mCollideSurface>>}, // 0x792e70
    {"SetCollideEntity","Projectile:SetCollideEntity(onoff)",
        Invoke<Flag<&Projectile::mCollideEntity>>}, // 0x792fd0
    {"StayUnderwater","Projectile:StayUnderwater(onoff)",
        Invoke<Flag<&Projectile::mStayUnderwater>>}, // 0x793130
    {"TrackTarget","Projectile:TrackTarget(onoff)",
        Invoke<Flag<&Projectile::mTrackTarget>>}, // 0x793290
    {"SetStayUpright","Projectile:SetStayUpright(truefalse)",
        Invoke<Flag<&Projectile::mStayUpright,false>>}, // 0x7933f0
    {"SetVelocityAlign","Projectile:SetVelocityAlign(truefalse)",
        Invoke<Flag<&Projectile::mVelocityAlign,false>>}, // 0x793530
    {"SetCollideFriendly","Projectile:SetCollideFriendly(truefalse)",
        Invoke<Flag<&Projectile::mCollideFriendly,false>>}, // 0x793670
    {"GetCollideFriendly","Projectile:GetCollideFriendly()",
        Invoke<GetCollideFriendly>}, // 0x7937b0
    {"CreateChildProjectile","Projectile:CreateChildProjectile(blueprint)",
        Invoke<CreateChildProjectile>}, // 0x7938f0
    {"SetVelocityRandomUpVector","SetVelocityRandomUpVector(self)",
        Invoke<SetVelocityRandomUpVector>}, // 0x793b30
    {"ChangeMaxZigZag","Change the amount of zig zag",
        Invoke<Change<&CProjectileAttributes::mMaxZigZag>>}, // 0x793d40
    {"ChangeZigZagFrequency","Change the frequency of the zig zag",
        Invoke<Change<&CProjectileAttributes::mZigZagFrequency>>}, // 0x793eb0
    {"ChangeDetonateAboveHeight","Change the detonate above height for the projectile",
        Invoke<Change<&CProjectileAttributes::mDetonateAboveHeight>>}, // 0x794020
    {"ChangeDetonateBelowHeight","Change the detonate below height for the projectile",
        Invoke<Change<&CProjectileAttributes::mDetonateBelowHeight>>}, // 0x794190
};
} // namespace

ProjectileLuaBindings::ProjectileLuaBindings(LuaInitGroups& groups,Sim* sim) {
    Projectile::RegisterReflection();
    static const LuaBinding spawn{"CreateProjectile",
        "Entity:CreateProjectile(proj_bp, [ox, oy, oz], [dx, dy, dz]",Invoke<EntityProjectile>};
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,spawn,"Entity",&EntityMethods(),sim));
    static const LuaBinding atBone{"CreateProjectileAtBone",
        "Entity:CreateProjectileAtBone(projectile_blueprint, bone)",Invoke<EntityProjectileAtBone>};
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,atBone,"Entity",&EntityMethods(),sim));
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(
            groups.sim,method,"Projectile",&ProjectileMethods(),sim));
}
} // namespace Moho