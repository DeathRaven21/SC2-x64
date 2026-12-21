#include "ProjectileArchive.h"
#include "Projectile.h"
#include "AniManipulatorFields.h"
#include "AttackerTaskReflect.h"
#include "CommandTargetReflect.h"
#include "EntityArchive.h"
#include "SimReflect.h"
#include <stdexcept>

namespace Moho {
namespace {
using namespace gpg;

void SaveArgs(WriteArchive* a,void* p,int,RRef*,SerSaveConstructResult* result) { // 0x78d7a0
    RRef owner{};
    WriteSim(*a,static_cast<Projectile*>(p)->mSim,&owner);
    result->mState=kTrackUnowned;
}
void Construct(ReadArchive* a,int,RRef*,SerConstructResult* result) {          // 0x78d950
    Sim* sim=nullptr;
    RRef owner{};
    ReadSim(*a,sim,&owner);
    if (!sim) throw std::runtime_error("Projectile archive requires a simulation");
    result->SetUnowned(REF_MakeDynamic(new Projectile(*sim)),0);
}

// 0x78f0f0, 0x78f5d0. The order of fields differs from their order in memory.
// Version zero omits just the projectile-to-projectile collision toggle.
template<class Archive> void Fields(Archive* a,void* p,int version,RRef*) {
    using namespace ani_fields;
    constexpr bool read=std::is_same_v<Archive,ReadArchive>;
    auto& shot=*static_cast<Projectile*>(p);
    Field<Entity>(*a,shot);
    Field<ManyToOneBroadcaster<EProjectileImpactEvent>>(*a,shot);
    Field<WeakPtr<Entity>>(*a,shot.mLauncher);
    Field(*a,shot.mVelocity);
    Field(*a,shot.mRotationalVelocity);
    Field(*a,shot.mScaleVelocity);
    Value(*a,shot.mImpactTime);
    Value(*a,shot.mCollideSurface);
    Value(*a,shot.mCollideEntity);
    Value(*a,shot.mTrackTarget);
    Value(*a,shot.mVelocityAlign);
    Value(*a,shot.mStayUpright);
    Value(*a,shot.mLeadTarget);
    Value(*a,shot.mStayUnderwater);
    Value(*a,shot.mDestroyOnWater);
    Value(*a,shot.mTurnRate);
    Value(*a,shot.mMaxSpeed);
    Value(*a,shot.mAcceleration);
    Field(*a,shot.mGravity);
    Field(*a,shot.mTargetPosition);
    Value(*a,shot.mGroundTarget);
    Value(*a,shot.mDamage);
    Value(*a,shot.mDamageRadius);
    Value(*a,shot.mAssignedDamage);
    if constexpr (read) a->ReadString(&shot.mDamageType);
    else a->WriteString(shot.mDamageType);
    Field(*a,shot.mTarget);
    Field(*a,shot.mImpactPosition);
    Field<WeakPtr<Entity>>(*a,shot.mImpactEntity);
    if constexpr (read) {
        unsigned tick;
        a->ReadUInt(&tick);
        shot.mExpirationTick=static_cast<int>(tick);
    } else a->WriteUInt(static_cast<unsigned>(shot.mExpirationTick));
    Value(*a,shot.mUnderwater);
    Value(*a,shot.mBounces);
    Value(*a,shot.mBounceCount);
    Value(*a,shot.mHasPendingVelocity);
    Field(*a,shot.mPendingVelocity);
    Value(*a,shot.mBounceVelDamp);
    Value(*a,shot.mNextZigZag);
    Field(*a,shot.mZigZag);
    Field(*a,shot.mAttributes);
    Value(*a,shot.mCollideFriendly);
    if (version>0) Value(*a,shot.mCollideProjectile);
    auto impact=static_cast<EImpactType>(shot.mImpactKind);
    Field(*a,impact);
    if constexpr (read) shot.mImpactKind=int(impact);
}
} // namespace

void PROJECTILE_RegisterArchive() {
    ENTITY_RegisterArchive();
    TARGET_RegisterReflection();
    ATTACKER_RegisterTasks();
    Projectile::RegisterReflection();
    static SerSaveConstructHelper<Projectile> save(SaveArgs);
    static SerConstructHelper<Projectile> create(Construct,[](void* p){ delete static_cast<Projectile*>(p); });
    static SerSaveLoadHelper<Projectile> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho
