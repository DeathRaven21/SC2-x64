#pragma once
#include "IUnit.h"
#include "ScriptObject.h"
#include "STIUnitVariable.h"
#include "UserCommandQueue.h"
#include "STIEntityInfo.h"
#include "VisionDB.h"
#include <memory>
#include <set>
#include <string>

namespace Moho {
class RUnitBlueprint;
class RRuleGameRules;
class UserArmy;
class UserOrderContext;

// UI units own local predictions, separate from the simulation's queues.
class UserUnit : public UserEntity, public IUnit, public CScriptObject {
public:
    using UserEntity::mWeakHead;
    static UserUnit* FromWeakHead(WeakLink** head) {
        return static_cast<UserUnit*>(UserEntity::FromWeakHead(head));
    }
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<UserUnit>(); } // 0xab50c0
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }       // 0xab50e0
    static void RegisterReflection();
    float TransportLoad() const { return 1.f; }                               // 0xab51a0
    bool IsBeingBuilt() const { return mBeingBuilt; }                          // 0xabe8b0
    const std::string& GetDevText() const { return mUnitVariable.mUnknown78[1]; } // 0xab5260
    bool IsIdleFactoryType() const { return mIdleFactoryType; }                // 0xab52b0
    UserEntity* GuardTarget(const UserEntityMap& entities) const {             // 0xab5380
        auto it=entities.find(mUnitVariable.mUnknownD4[1].value);
        return it==entities.end() ? nullptr : it->second;
    }
    bool HasState(int index) const;                                           // 0xab5270
    bool IsSelectable(const RRuleGameRules*) const;                           // 0xab6b50
    void InitializeQueues(UserCommandDB&,const RRuleGameRules&,UserArmy* owner=nullptr);
    bool IsQueueIdle() const {                                                 // 0xab7480
        return !mUnitVariable.mFlags68[2] && mQueue && mQueue->Commands().empty();
    }
    void LeaveArmy(UserArmy*);                                                // 0xab5da0, 0xab7120
    int QuickSelectPriority() const;
    const UnitAbilityInfo* GetAbility(int index) const;                       // 0xab8070
    const UnitAbilityInfo* FindAbility(const std::string& id) const;           // 0xab80b0
    void AddSelectionSet(const char* name);                                    // 0xa88240
    void RemoveSelectionSet(const char* name);                                 // 0xab5460
    bool HasSelectionSet(const char* name) const;                              // 0xab54f0
    void InheritSelectionSets(const UserUnit* source,lua_State*);              // 0xab65f0
    void Apply(UserOrderContext&,const SSTIUnitVariableData&,unsigned flags);  // 0xab6d80
    void Advance(unsigned beat,UserArmy* owner,VisionDB* vision=nullptr,unsigned focusArmy=~0u); // 0xab7120
    void UpdateVision(const UserArmy*,VisionDB*,unsigned focusArmy);           // 0xab7340
    std::unique_ptr<UserCommandQueue> mQueue,mAlternateQueue,mFactoryQueue;      // +0x680..688
    unsigned mFlags698=0;                                                     // +0x698, bit 3 tests build-site obstacles
    EntId mAttachedTo{0xf0000000u};                                            // +0xb0
    SSTIUnitVariableData mUnitVariable;                                         // +0x228
    bool mIdleEngineerType=false,mIdleFactoryType=false,mIdleExperimentalType=false; // +0x21d..21f
    bool mIdle=false;                                                         // +0x6bc
    unsigned mAttachmentCount=0;                                               // +0xb8, +0xbc
    std::unique_ptr<VisionDB::Handle> mVision;                                 // +0x18
    EntityAttributes mEntityAttributes{};                                      // +0x130
    gpg::Vector3 mVisionFrom{};                                                // +0x9c
    SSTIUnitConstantData mUnitConstant;                                        // +0x1fc
    bool mFlag220=false,mFlag221=false;
    std::array<std::shared_ptr<CAniPose>,2> mPoses;                             // +0x1c,+0x24
    ScopedWeakPtr<UserEntity> mBuilder;                                        // +0x678
    std::set<std::string> mSelectionSets;                                      // +0x68c
};
} // namespace Moho
