#pragma once
#include "IUnit.h"
#include "PhysBody.h"
#include "UnitGuard.h"
#include "UnitEconomy.h"
#include "RaisedPlatform.h"
#include "AniActor.h"
#include "CommandUnits.h"
#include "Formation.h"
#include "TargetWaterSide.h"
#include "Entity.h"
#include "STIUnitVariable.h"
#include "gpg/Rect.h"

namespace Moho {
class CUnitCommandQueue;
class NavigationAgent;
class IAiCommandDispatch;
class IAiSiloBuild;
class IAiCommandILDispatch;
class CUnitCommandIL;
class CUnitMotion;
class CEconomyEvent;
class IAiNavigator;
class IAiBuilder;
class IAiAttacker;
class UnitWeapon;
class IAiTransport;
struct UnitVendor;
class AiSkirmishBase;
class AiSkirmishItem;
class CPlatoon;
class UnitCostumes;
struct UnitLifecycle;
class CAnimTree;
class UnitAnimationMap;

struct TrackedDamage {                                                       // 0x794640
    ScopedWeakPtr<Unit> mSource;
    float mAmount;
    int mTick;

    TrackedDamage(Unit* source,float amount,int tick);
};

class Unit : public IUnit, public Entity {                                     // 0x13759e4
public:
    using Entity::Entity;
    // WeakPtr<Unit> links to the IUnit chain at the start of the object.
    // WeakPtr<Entity> and WeakPtr<CScriptObject> use the other chain.
    static Unit* FromWeakHead(WeakLink** head) {
        return static_cast<Unit*>(IUnit::FromWeakHead(head));
    }
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                     // 0x7946d0
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x7946f0
    using IUnit::AsUnit;
    using Entity::GetNavigationAgent;
    Unit* AsUnit() override { return this; }
    EntId GetId() const { return mConstant.mEntity; }                          // 0x794740
    const gpg::Vector3& GetPosition() const { return mVariable.mTransform28.position; }
    const VTransform& GetTransform() const { return mVariable.mTransform28; }
    RUnitBlueprint* GetUnitBlueprint() const;                                 // 0x79ba70
    bool IsDead() const { return mVariable.mUnknown115; }                     // 0x7947b0
    bool IsDestroyed() const { return mUnknown1A1; }                          // 0x7947c0
    bool HasUnitMotion() const { return mUnitMotion!=nullptr; }               // 0x7947d0
    bool IsBeingBuilt() const { return mVariable.mUnknown114; }                // 0x7947e0
    LuaObject GetLuaObject() const { return Table(); }                         // 0x794770
    bool IsIdle() const;                                                      // 0x79a5f0
    static Unit* FromRef(gpg::RRef);                                         // 0x64fe60
    static Unit* RequireLiveOrExpired(lua_State*,int index);                  // 0x64e6d0
    static Unit* Require(lua_State*,int index);                               // 0x64e5a0
    bool CanBuild(const RUnitBlueprint&) const;                               // 0x79d170
    bool IsMovingOrBuilding() const;                                          // 0x79a5a0
    bool HasState(int index) const;                                           // 0x794950
    UnitAttributes& GetAttributes() { return mUnitVariable.mAttributes; }      // 0x794720
    const UnitAttributes& GetAttributes() const { return mUnitVariable.mAttributes; }
    CAniPose* CurrentPose() const { return mActor ? mActor->mPose.get() : nullptr; }
    VTransform WorldPose(int bone) const override;                             // 0x79daf0
    VTransform LocalPose(int bone) const override;                             // 0x79d950
    gpg::Vector3 TargetPosition(int index) const;                             // 0x79e9c0
    bool SelectTargetBone(int& index,TargetWaterSide) const;                 // 0x79e640, 0x79e810
    bool SelectTargetBone(int& index) const;                                  // 0x79e5d0

    gpg::Vector3 GetVelocity() const override;                                 // 0x79c8e0
    UnitWeapon* WeaponByLabel(const std::string&) const;                       // 0x79c9b0
    UnitWeapon* WeaponAt(unsigned index) const;                               // 0x79c990
    unsigned WeaponCount() const;                                             // 0x79c970

    SSTIUnitConstantData mUnitConstant;                                       // +0x2d4
    SSTIUnitVariableData mUnitVariable;                                       // +0x2f8
    CUnitCommandQueue* mCommandQueue=nullptr;                                 // +0x75c
    CUnitCommandQueue* mAlternateQueue=nullptr;                                // +0x760
    CUnitCommandIL* mCommandIL=nullptr;                                       // +0x764
    NavigationAgent* mNavigationAgent=nullptr;                                // +0x768
    ScopedWeakPtr<Unit> mRelatedUnit;                                          // +0x774
    std::unique_ptr<CAniActor> mActor;                                       // +0x82c
    IAiCommandDispatch* mDispatch=nullptr;                                     // +0x84c
    IAiCommandDispatch* mAlternateDispatch=nullptr;                            // +0x850
    IAiCommandILDispatch* mDispatchIL=nullptr;                                 // +0x854
    IAiSiloBuild* mSiloBuild=nullptr;                                         // +0x860
    CUnitMotion* mUnitMotion=nullptr;                                         // +0x758
    ScopedWeakPtr<Entity> mBuildTarget;                                        // +0x78c
    IAiNavigator* mNavigator=nullptr;                                         // +0x858
    IAiBuilder* mBuilder=nullptr;                                             // +0x85c
    ScopedWeakPtr<IUnit> mUnit890;                                            // +0x890
    AiSkirmishBase* mSkirmishBase=nullptr;                                    // +0x880
    IAiAttacker* mAttacker=nullptr;                                          // +0x848
    ScopedWeakPtr<Unit> mUnit77C;                                              // +0x77c
    IAiTransport* mTransport=nullptr;                                         // +0x864
    UnitVendor* mVendor=nullptr;                                              // +0x844
    gpg::Rect2i mReservedArea{};                                              // +0x8b4
    bool mUnknown9B3=false;                                                   // +0x9b3
    bool mUnknown9B1=false;                                                   // +0x9b1
    bool mUnknown9AF=false;                                                   // +0x9af
    float mCaptureRate=0;                                                    // +0x98c, accumulated from captors
    CPlatoon* mPlatoon=nullptr;                                              // +0x888, borrowed
    ScopedWeakPtr<Unit> mUnit784;                                             // +0x784, movement target
    ~Unit() override;
    int Update() override;                                                    // 0x79bee0
    void SetGuardTarget(Unit*);                                               // 0x799cb0
    void SetEscortTarget(Unit*);                                              // 0x799d70
    void AddGuard(Unit*);                                                     // 0x79dc70
    void RemoveGuard(Unit*);                                                  // 0x79dcb0
    IFormationInstance* GuardFormation() const { return mGuardFormation.get(); } // 0x79dce0
    void AddEscort(Unit*);                                                    // 0x79dd00
    void RemoveEscort(Unit*);                                                 // 0x79dd30
    Unit* GuardTarget() const { return mGuardTarget.Get(); }                  // 0x6928a0
    Unit* EscortTarget() const { return mEscortTarget.Get(); }                // 0x6928d0
    Unit* FirstCommandUnit() const;                                           // 0x79b8f0

    ScopedWeakPtr<Unit> mGuardTarget;                                         // +0x79c
    CommandUnits mGuards;                                                     // +0x7b0
    std::unique_ptr<IFormationInstance> mGuardFormation;                     // +0x7d8
    ScopedWeakPtr<Unit> mEscortTarget;                                        // +0x7dc
    CommandUnits mEscorts;                                                    // +0x7f0
    bool mUnknown9B2=false;                                                   // +0x9b2
    UnitCostumes* mCostumes=nullptr;                                          // +0x840
    CAnimTree* mUnitAnimation=nullptr;                                    // +0x830
    std::unique_ptr<UnitGuardState> mGuardState=std::make_unique<UnitGuardState>();
    std::uint8_t mTerrainType=0;                                              // +0x9a8
    std::unique_ptr<SPhysBody> mBody;                                         // Entity+0x2a4
    SPhysBody& RequireBody();                                                 // 0x75ed30
    ScopedWeakPtr<Entity> mAttackTarget;                                      // +0x794
    void SetAttackTarget(Entity* target) {                                    // 0x799c90
        mAttackTarget.Set(target);
        mUnknown9B2=true;
    }
    UnitEconomy mEconomy;                                                      // +0x81c, +0x824..828, +0x9a9, +0x9b4
    std::unique_ptr<RaisedPlatformData> mRaisedPlatformData;                   // +0x76c..770
    AiSkirmishItem* mSkirmishItem=nullptr;                                    // +0x884
    float mTransportLoad=-1;                                                 // +0x868
    float TransportLoad();                                                    // 0x79ba80
    float Materialize(float amount);                                           // 0x79d260
    void AwardExperience(int amount);                                          // 0x79d0f0
    void NotifyRebuilders() const;                                             // 0x79a7f0
    bool HasAbilities() const { return !mUnitVariable.mAbilities.empty(); }    // 0x794a50
    void DisableAllAbilities();                                               // 0x799520
    bool CanBuildUpgradeModule(const std::string&) const;                     // 0x799590
    void SetUpgrade(const std::string&,bool);                                  // 0x799730, 0x7998a0
    void UpdateSpeed();                                                       // 0x79c600
    std::vector<ScopedWeakPtr<CEconomyEvent>> mEconomyEvents;                 // +0x878
    void TakeDamage(Entity* instigator,float amount,const char* reason);       // 0x79e3e0
    void RecordDamage(Unit* source,float amount);                              // 0x79cb30
    void DistributeExperience(Entity* instigator);                             // 0x79ccb0
    int mLastBuildTick=0;                                                     // +0x818
    std::vector<std::unique_ptr<TrackedDamage>> mTrackedDamage;               // +0x97c
    std::shared_ptr<UnitLifecycle> mLifecycle;
    UnitAnimationMap* mAnimationMap=nullptr;                                  // +0x83c
    UnitLifecycle& EnsureLifecycle();
    void CleanupAfterDeath();                                                 // 0x79b240
    void ReleaseCommandHandlers();                                            // 0x79c4f0
    void SetBuildTarget(Entity* target);                                     // 0x799c50
    void AddPathBlocker();                                                    // 0x799df0
    void RemovePathBlocker();                                                 // 0x79a0f0
};
// Both bases own a WeakObject. Select the IUnit subobject explicitly.
template<> inline void WeakPtr<Unit>::Set(Unit* unit) {
    WeakLink::Set(unit ? &static_cast<IUnit*>(unit)->mWeakHead : nullptr);
}
} // namespace Moho
