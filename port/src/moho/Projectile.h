#pragma once
#include "Entity.h"
#include "ManyToOne.h"
#include "ProjectileAttributes.h"
#include "CUnitCommand.h"

namespace Moho {
// Input references are borrowed for the duration of CreateProjectile.
struct ProjectileLaunch {
    Sim& sim;
    SimArmy* army;
    Entity& launcher;
    VTransform pose;
    float damage;
    float damageRadius;
    std::string damageType;
    const SCommandTarget& target;
    bool collideFriendly;
    int salvoSize;
};

class Projectile : public Entity, public ManyToOneBroadcaster<EProjectileImpactEvent> { // 0x13747f4
public:
    Projectile();
    explicit Projectile(Sim&);                                               // 0x789b10, archive shell
    ~Projectile() override;                                                   // 0x789dc0
    static int InstanceCount();                                               // 0x78dfd0
    static void RegisterReflection();                                         // 0x78d5e0
    gpg::RType* GetClass() const override;                                     // 0x789560
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x789580
    static Projectile* FromWeakHead(WeakLink** head) {
        return static_cast<Projectile*>(Entity::FromWeakHead(head));
    }
    RProjectileBlueprint* GetProjectileBlueprint() const;                     // 0x7895a0
    SimArmy* GetArmy() const { return mArmy; }                                 // 0x7895b0
    Entity* Launcher() const { return mLauncher.Get(); }                       // 0x7895c0
    CProjectileAttributes& Attributes() { return mAttributes; }                // 0x7895e0
    bool CollidesFriendly() const { return mCollideFriendly; }                  // 0x789600
    void SetTarget(const SCommandTarget& target) { mTarget=target; }           // 0x789610
    int Update() override;                                                    // 0x78abd0
    void SetLifetime(float seconds);                                         // 0x78cc50
    void Impact();                                                           // 0x78cc90
    void Track(VTransform&);                                                  // 0x78b650
    static void TurnTowards(draw::Rotation&,gpg::Vector3,float radians);        // 0x789930
    static gpg::Vector3 ProjectVelocity(gpg::Vector3 axis,gpg::Vector3 velocity); // 0x78fe30
    static gpg::Vector3 RedirectRotation(gpg::Vector3 axis,gpg::Vector3 spin);  // 0x78ff60
    float RotationalVelocityX() const { return mRotationalVelocity.x; }        // 0x789620

    float mAssignedDamage=0;                                                  // +0x344
    gpg::Vector3 mGravity{};                                                  // +0x2d0
    gpg::Vector3 mPendingVelocity{},mImpactPosition{},mTargetPosition{};        // +0x2dc..+0x2fc
    gpg::Vector3 mRotationalVelocity{},mScaleVelocity{},mVelocity{},mZigZag{};  // +0x300..+0x32c
    float mBounceVelDamp=.5f,mImpactTime=-1;
    float mDamage=0,mDamageRadius=0,mAcceleration=0;
    float mMaxSpeed=0,mTurnRate=0;                                            // +0x348
    int mExpirationTick=0,mBounceCount=0,mBounces=0,mNextZigZag=0;
    ScopedWeakPtr<Entity> mImpactEntity,mLauncher;                            // +0x360,+0x368
    std::string mDamageType;                                                  // +0x370
    int mImpactKind=3;
    CProjectileAttributes mAttributes;                                        // +0x390
    bool mCollideFriendly=false,mCollideProjectile=false,mDestroyOnWater=false;
    bool mCollideSurface=false,mCollideEntity=false,mUnderwater=false;
    bool mLeadTarget=false,mHasPendingVelocity=false,mStayUnderwater=false;
    bool mStayUpright=false,mTrackTarget=false,mGroundTarget=false,mVelocityAlign=false;
    SCommandTarget mTarget{static_cast<Entity*>(nullptr)};                    // +0x3b4

private:
    Projectile(Sim&,RProjectileBlueprint&,EntId);
    void Launch(const ProjectileLaunch&);                                     // 0x789ed0
    friend std::unique_ptr<Projectile> CreateProjectile(RProjectileBlueprint*,const ProjectileLaunch&);
};

void FollowProjectile(Sim&,const ProjectileCameraFollow&);                    // 0x790850

// Returns an active entity. The caller owns it until the simulation takes
// responsibility for retiring it through its normal destruction queue.
std::unique_ptr<Projectile> CreateProjectile(RProjectileBlueprint*,const ProjectileLaunch&); // 0x7908b0
} // namespace Moho
