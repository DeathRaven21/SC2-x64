#pragma once
#include "AiAttacker.h"
#include "ManyToOne.h"
#include "ProjectileAttributes.h"
#include "UnitWeapon.h"

namespace Moho {
class CAiAttackerImpl;
class Projectile;
std::unique_ptr<IAiAttacker> CreateAiAttacker(Unit&);                          // 0x6934c0

class LAiAttackerImpl : public CTask {
public:
    explicit LAiAttackerImpl(CAiAttackerImpl* attacker=nullptr);              // 0x693160
    ~LAiAttackerImpl() override;                                               // 0x693200
    int Execute() override;                                                   // 0x696490
    static int InstanceCount();
    CAiAttackerImpl* mAttacker;                                               // +0x1c
};
enum ECollisionBeamEvent : int {};

class CAcquireTargetTask : public CTask,
                           public ManyToOneListener<EProjectileImpactEvent>,
                           public ManyToOneListener<ECollisionBeamEvent> {
public:
    CAcquireTargetTask();                                                      // 0x696640
    CAcquireTargetTask(CAiAttackerImpl*,UnitWeapon*);                          // 0x696820
    ~CAcquireTargetTask() override;                                            // 0x696780
    static int InstanceCount();
    int Execute() override;                                                   // 0x6968d0
    int Interval() const;
    void OnEvent(EProjectileImpactEvent) override;                             // 0x6973e0
    void OnEvent(ECollisionBeamEvent) override;                                // 0x697440
    void Impact(int event);
    void Miss();                                                               // 0x6971d0
    bool CanInitiateAttack() const;                                            // 0x696fe0
    void WakeForTarget();                                                      // 0x6970b0

    UnitWeapon* mWeapon=nullptr;                                              // +0x28
    CAiAttackerImpl* mAttacker=nullptr;                                       // +0x2c
    Unit* mUnit=nullptr;                                                      // +0x30
};

class CAiAttackerImpl : public IAiAttacker, public CScriptObject {            // 0x1367f84, 0x1368034
public:
    CAiAttackerImpl()=default;                                                // 0x6936c0
    explicit CAiAttackerImpl(Unit&);                                          // 0x6937e0
    ~CAiAttackerImpl() override;                                              // 0x693990
    gpg::RType* GetClass() const override;                                    // 0x692f30
    gpg::RRef GetDerivedObjectRef() override;                                 // 0x692f50

    void PushToLua(lua_State*) const;                                         // 0x693000
    Unit* Owner() const { return mUnit; }                                     // 0x692f70
    CTaskStage& Stage() { return mStage; }                                    // 0x692f90
    UnitWeapon* AddWeapon(const RWeaponBlueprint&) override;                  // 0x6948b0
    unsigned WeaponCount() const override { return unsigned(mWeapons.size()); } // 0x692fa0
    UnitWeapon* WeaponAt(unsigned) const override;                            // 0x694a80
    UnitWeapon* WeaponByLabel(const std::string&) const override;             // 0x694ab0
    UnitWeapon* PrimaryWeapon() const override { return mPrimary; }            // 0x693c50
    void SetPrimaryWeapon(UnitWeapon* w) override { if (w) mPrimary=w; }      // 0x693c60
    void SetAttackEnabled(bool enabled) override { mEnabled=enabled; }         // 0x692fd0
    bool AttackEnabled() const { return mEnabled; }                           // 0x692fe0
    bool UsesMeleeRange() const override { return mMelee; }                   // 0x692ff0
    void SetRetryTicks(int ticks) { mRetryTicks=ticks; }                      // 0x692fc0
    void ResetEvent() override { mEvent={}; }                                 // 0x692fb0
    void SetEvent(EAiAttackerEvent);                                          // 0x694320
    bool IsBeingReclaimedOrCaptured(Entity*) const;                           // 0x694420
    bool BeyondGuardRadius(const CAiTarget&) const override;                   // 0x6959e0
    bool BeyondEscortRadius(const CAiTarget&) const;                           // 0x695bb0
    void UpdateDesiredTarget();                                               // 0x696290
    float TrackingRadius() const override;                                     // 0x693c70
    bool CanTarget(Entity*) const;                                            // 0x693d90
    bool CanTarget(const CAiTarget&) const;                                    // 0x693e70
    bool InRange(const CAiTarget&) const;                                      // 0x693f50
    bool InRange(const UnitWeapon*,const CAiTarget&) const override;          // 0x694000
    bool InRadius(gpg::Vector3) const override;                                // 0x694050
    bool InRadius(const UnitWeapon*,gpg::Vector3) const;                      // 0x6940f0
    bool InHoverRange(const CAiTarget&) const override;                        // 0x694160
    bool TooClose(const CAiTarget&) const override;                            // 0x694190
    bool TrajectoryClear(UnitWeapon&,const CAiTarget&) const override;         // 0x694250
    Entity* ChooseTarget(UnitWeapon&,const Candidates&,float,bool) override;   // 0x694df0
    Projectile* ChooseProjectile(UnitWeapon&) const;                           // 0x6956b0
    Entity* ParentTarget(const UnitWeapon&) const;                              // 0x694cc0
    void AssignFocus(Entity*) override;                                        // 0x696240
    void OnDestroy() override;                                                // 0x693b30
    void OnHaltFire() override;                                               // 0x694650
    bool HasTarget() const;                                                   // 0x693b80
    const SCommandTarget& DesiredTarget() const override { return mDesired; }   // 0x692f80
    void SetDesiredTarget(const SCommandTarget&) override;                    // 0x6946b0
    void SetTargetTaskWaiting(UnitWeapon&,bool) override;                     // 0x694350

    void Monitor(UnitWeapon&,ManyToOneBroadcaster<EProjectileImpactEvent>*) override; // 0x694bc0
    void Monitor(UnitWeapon&,ManyToOneBroadcaster<ECollisionBeamEvent>*);      // 0x694c40

    Unit* mUnit=nullptr;                                                      // +0x40
    UnitWeapon* mPrimary=nullptr;                                             // +0x44
    ScopedWeakPtr<CTaskThread> mThread;                                       // +0x48
    int mRetryTicks=0;                                                        // +0x50
    CTaskStage mStage;                                                        // +0x54
    CAiTarget mDesired;                                                       // +0x68
    EAiAttackerEvent mEvent{};                                                // +0x88
    std::vector<std::unique_ptr<UnitWeapon>> mWeapons;                        // +0x8c
    std::vector<std::unique_ptr<CAcquireTargetTask>> mTargetTasks;            // +0x9c
    bool mEnabled=false,mMelee=false;                                         // +0xac,+0xad
};
} // namespace Moho
