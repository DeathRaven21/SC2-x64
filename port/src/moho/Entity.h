#pragma once
#include "ScriptObject.h"
#include "ScopedWeakPtr.h"
#include "STIEntityVariable.h"
#include "STIEntityInfo.h"
#include "Sim.h"
#include <string>
#include <vector>

namespace Moho {
class IUnit;
class Unit;
class NavigationAgent;
class CollisionBeam;
class Prop;
class Projectile;
struct SFootprint;
class ReconBlip;
class SimArmy;
class Entity;
struct EntitySpatialState;

class EntityPreTick {
public:
    virtual void Tick()=0;
    virtual ~EntityPreTick()=default;
};

class EntityMotion {
public:
    virtual void Attach(Entity&)=0;
    virtual void Tick(Entity&)=0;
    virtual ~EntityMotion()=default;
};

class Entity : public CScriptObject, public CTask {                            // 0x1371a24
public:
    explicit Entity(Sim* sim=nullptr,CTaskThread* thread=nullptr);
    // Active constructors consume an ID reserved by EntityDB.
    Entity(Sim&,unsigned flags);                                              // 0x75d460, archive shell
    Entity(Sim&,EntId,unsigned flags);                                        // 0x75dc80
    Entity(Sim&,const LuaObject& table,EntId);                                // 0x75da30
    Entity(Sim&,REntityBlueprint&,EntId,unsigned flags);                     // 0x75d750
    ~Entity() override;                                                       // 0x75e140
    std::string Describe() const override;                                      // 0x75e830
    static int InstanceCount();                                              // 0x763d10
    void ResetCollision();                                                    // 0x761b90
    gpg::RType* GetClass() const override;                                     // 0x75c610
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x75c630
    static void RegisterReflection();
    static Entity* Require(lua_State*,int index);                             // 0x6650d0
    int BoneCount() const;                                                     // 0x75e760
    static Entity* FromWeakHead(WeakLink** head) {
        return static_cast<Entity*>(CScriptObject::FromWeakHead(head));
    }
    virtual Unit* AsUnit() { return nullptr; }                                 // 0x67a420
    virtual ReconBlip* AsBlip() { return nullptr; }                            // 0x758320
    Projectile* AsProjectile();                                               // 0x67a450, 0x7895f0
    Prop* AsProp();                                                           // 0x67a440, 0x806c30
    IUnit* AsIUnit();                                                         // 0x67a430, 0x7aef50
    CollisionBeam* AsCollisionBeam();                                        // 0x67a460, 0x758390
    NavigationAgent* GetNavigationAgent();                                   // 0x67a480, 0x7aef60
    float GetUniformScale() const;                                            // 0x67a500
    int GetTextureSetIndex() const { return mVariable.mUnknown110; }          // 0x67a570
    float Materialize(float amount);                                          // 0x67a5b0
    unsigned ArmyIndex() const;                                               // 0x75e740
    bool HasFlag(unsigned index) const {                                      // 0x67a580
        return (unsigned(mVariable.mUnknown18)&(1u<<(index&31)))!=0;
    }
    bool IsBeingBuilt() const { return mVariable.mUnknown114; }                // 0x67a490
    const SFootprint* GetFootprint() const;                                   // 0x75e4b0
    const char* GetBlueprintId() const;                                      // 0x75e720
    bool HasCategory(const std::string&) const;                                // 0x761d90
    const char* BoneName(int index) const;                                      // 0x75e790
    int FindBone(const char*) const;                                          // 0x75e7d0
    virtual VTransform WorldPose(int bone) const;                             // 0x760320
    virtual VTransform LocalPose(int bone) const;                             // 0x760460
    VTransform AttachedTransform() const;                                     // 0x760640
    void SetPending(const VTransform&,float scale);                            // 0x75e950
    void ApplyPending();                                                      // 0x75e9d0
    void PlaceIntel();                                                        // 0x75ebc0
    void RefreshBounds();                                                     // 0x75ec20
    void UpdateCollision();                                                   // 0x75ec70, 0x79ec60
    float AdjustProgress(float amount);                                        // 0x75e8e0
    void SetHealth(float);                                                    // 0x75fe00
    void AdjustHealth(Entity* source,float amount);                            // 0x75fd40
    void SetPose(const VTransform&);                                           // 0x75ecb0
    void AddLight(const DynamicLight&);                                        // 0x760020
    void SetMotion(std::unique_ptr<EntityMotion>);                             // 0x7605c0
    int Execute() override;                                                   // 0x760290
    virtual int Update();                                                     // 0x760590

    virtual gpg::Vector3 GetVelocity() const;                                  // 0x75e880

    struct DirtyLink : gpg::DListNode {
        Entity* entity;
        explicit DirtyLink(Entity* e) : entity(e) {}
        ~DirtyLink() { Unlink(); }
    };
    DirtyLink mDirty{this};                                                    // +0x60
private:
    // The counter brackets the variable data and all later components. Its
    // destructor also balances construction failures and keeps the count live
    // while the last reference to a mesh or an intel handle is released.
    struct LiveCount {
        LiveCount();
        LiveCount(const LiveCount&)=delete;
        LiveCount& operator=(const LiveCount&)=delete;
        ~LiveCount();                                                         // 0x7629e0
    };
#ifdef _MSC_VER
    [[msvc::no_unique_address]]
#else
    [[no_unique_address]]
#endif
    LiveCount mLiveCount;
public:
    SSTIEntityVariableData mVariable;                                         // +0x70
    SSTIEntityConstantData mConstant;                                         // +0x190
    bool mUnknown1A1=false;
    bool mUnknown1A2=false;                                                    // +0x1a2, entity set filter
    Sim* mSim=nullptr;                                                         // +0x1a4
    SimArmy* mArmy=nullptr;                                                    // +0x1a8
    VTransform mPendingCoords{{1,0,0,0},{}};                                  // +0x1ac
    float mPendingScale=1;
    int mLastTick=-1;                                                        // +0x1d0
    std::vector<ScopedWeakPtr<Entity>> mAttachedEntities;                     // +0x1e0
    ScopedWeakPtr<Entity> mParent;                                             // +0x1ec
    int mParentBone=-1,mBone=-1;
    VTransform mAttachOffset{{1,0,0,0},{}};
    EntityPreTick* mPreTick=nullptr;                                          // +0x248
    std::unique_ptr<EntityMotion> mMotion;
    std::unique_ptr<EntitySpatialState> mSpatial;
    std::string mStatsName;                                                   // +0x288
    bool mTrackWeaponStats=false;                                            // +0x2b5
    bool mUnknown1A0=false,mUnknown1A3=false,mUnknown2B4=false;
    bool mRegistered=false;                                                   // Native EntityDB ownership flag.
    int :32; // Preserve the existing native offsets until the next layout rebuild.
    int mUnknown1D8=5;
    int mUnknown238=2,mUnknown23C=2,mUnknown240=4,mUnknown244=2;
    std::string StatsName() const { return mStatsName; }                      // 0x772840
private:
    Entity(Sim&,const LuaObject& prototype);
protected:
    void Activate(EntId);                                                     // 0x75dec0
};
} // namespace Moho
