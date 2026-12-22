#pragma once
#include "BoundsReflect.h"
#include "CommandTargetReflect.h"
#include "ScriptEvent.h"
#include "WeaponAttributes.h"
#include "FireWeaponTask.h"
#include "ScopedWeakPtr.h"
#include "EntityCategory.h"
#include <memory>
#include <vector>

namespace Moho {
class Unit;
class IAiAttacker;
class CAiAttackerImpl;
class RWeaponBlueprint;
class RProjectileBlueprint;
class Projectile;

struct SBlackListInfo {
    ScopedWeakPtr<Entity> mEntity;
    int mTicks=0;
};
void BLACKLIST_RegisterReflection();
void WEAPONPRIORITY_RegisterReflection();

// Command and targeting state. The owning unit keeps its weapons alive for the
// lifetime of a firing task. The task archive stores an unowned reference.
class UnitWeapon : public CScriptEvent {                                        // 0x137b048, 0x137b050
public:
    UnitWeapon()=default;                                                      // 0x7dcff0
    UnitWeapon(CAiAttackerImpl&,const RWeaponBlueprint&,int slot);             // 0x7dd210
    gpg::RType* GetClass() const override;                                     // 0x7dc490
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x7dc4b0
    static void RegisterReflection();                                         // 0x7dceb0
    static void RegisterWeakReflection();                                     // 0x75b820
    static UnitWeapon* FromWeakHead(WeakLink** head) {
        return static_cast<UnitWeapon*>(CScriptObject::FromWeakHead(head));
    }
    bool InitializeScript();                                                  // 0x7dd710
    void SetEnabled(bool);                                                    // 0x7de660
    float ReloadProgress() const;                                              // 0x7de580
    bool IsManual() const;                                                    // 0x7de730
    bool TriedGroundTarget() const;                                           // 0x692a40
    void ResetMissCount() { mMissCount=0; }                                   // 0x6929e0
    void IncrementMissCount() { mMissCount=int(unsigned(mMissCount)+1); }      // 0x6929f0
    bool HasAmmo() const;                                                     // 0x7de770

    // The targeting part of 0x7dd210. Script, firing tasks and the unit's
    // weapon list have their own initialization paths.
    void InitializeAim(Unit&,const RWeaponBlueprint&,const RProjectileBlueprint*,int slot);
    void SetAimLabel(const char* label) { if (label) mAimLabel=label; }         // 0x7dc4d0
    std::string AimLabel() const { return mAimLabel; }                         // 0x706b90
    void ResetAimCounter() { mAimCounter=0; }                                 // 0x7dc520
    void IncrementAimCounter() { ++mAimCounter; }                             // 0x7dc530
    void SetAim(gpg::Vector3 direction,float speed);                            // 0x706bd0
    void PickNewTargetAimSpot();                                              // 0x7df240
    void SetTarget(const CAiTarget&);                                          // 0x7df390
    void OnGotTarget();                                                       // 0x7df5e0
    Projectile* CreateProjectileAtBone(int bone);                            // 0x7df8e0
    void Fire();                                                              // 0x7df600
    bool CanFireAt(const CAiTarget&) const;                                    // 0x7de040
    gpg::Vector3 AimForward() const;                                           // 0x7de390
    gpg::Vector3 AimPosition() const;                                          // 0x7de4b0
    int RangeCheck(const gpg::Vector3&,float* distanceSq=nullptr) const;         // 0x7def60
    int MeleeRangeCheck(Entity&,float* distanceSq=nullptr) const;              // 0x7debc0
    int HoverRangeCheck(const CAiTarget&) const;                              // 0x7df1d0
    int RangeCheck(Entity*) const;                                             // 0x7df130
    int RangeCheck(const CAiTarget&,float* distanceSq=nullptr) const;            // 0x7df170
    bool UpdateTrajectory(bool force);                                         // 0x7e1140
    bool ValidateTrajectory(const CAiTarget&);                                 // 0x7e1190
    bool ValidateTrajectory(const Entity&);                                    // 0x7e1220
    bool ValidateTrajectory(gpg::Vector3);                                     // 0x7e1290

    bool CanTarget(Entity*) const;                                            // 0x7de820
    bool CanTarget(const CAiTarget&) const;                                     // 0x7deab0
    void ResetTargetPriorities();                                            // 0x7de500
    void SetProjectile(const std::string&);                                    // 0x7de5b0
    void ReserveBlacklist(unsigned count);                                    // 0x7e75d0
    void BlacklistTarget(Entity*);                                             // 0x7e0f10
    bool IsBlacklisted(const Entity*) const;                                   // 0x7e1020
    void UpdateBlacklist();                                                    // 0x7e1050
    void ClearBlacklist() { mBlackList.clear(); }                              // 0x7e1110

    Sim* mSim=nullptr;                                                        // +0x44
    const RWeaponBlueprint* mBlueprint=nullptr;                               // +0x48
    const RProjectileBlueprint* mProjectile=nullptr;                           // +0x4c
    Unit* mUnit=nullptr;                                                      // +0x54
    CAiTarget mTarget;                                                        // +0x5c
    unsigned mFlags7C=0;                                                      // +0x7c
    gpg::Vector3 mAimDirection=InvalidVector3f();                              // +0x80
    float mAimSpeed=0,mFiringRandomness=0;                                    // +0x8c,+0x90
    int mIndex=0,mAimBone=-1;                                                 // +0x94,+0x98
    unsigned mAimCounter=0;                                                    // +0xa0
    CWeaponAttributes mAttributes;                                             // +0xa4
    bool mEnabled=false,mAimReady=false,mHasFiringSolution=false,mTrajectoryClear=true; // +0x10c
    std::string mAimLabel;                                                    // +0x180
    std::vector<SBlackListInfo> mBlackList;                                   // +0x170
    EntityCategory mTargetRestrictDisallow,mTargetRestrictOnlyAllow;            // +0x110,+0x138
    std::vector<EntityCategory> mTargetPriorities;                             // +0x160
    IAiAttacker* mAttacker=nullptr;                                           // +0x50, borrowed
    std::unique_ptr<CFireWeaponTask> mTask;                                    // +0x58
    int mMissCount=0;                                                         // +0x9c
};

float AimSpeed(const RWeaponBlueprint&,gpg::Vector3 source,gpg::Vector3 target);
} // namespace Moho
