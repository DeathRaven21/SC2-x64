#pragma once
#include "STIStates.h"
#include "SimulationEnums.h"
#include "WeakObject.h"
#include "gpg/Geometry.h"

namespace Moho {
class REntityBlueprint;
class RRuleGameRules;
class UserUnit;
class UserCommandQueue;
// UI selections refer to the UserEntity weak chain, separate from a
// simulation Entity or the secondary IUnit chain of a UserUnit.
class UserEntity : public WeakObject {
public:
    virtual ~UserEntity()=default;
    static UserEntity* FromWeakHead(WeakLink** head) {
        return head ? static_cast<UserEntity*>(reinterpret_cast<WeakObject*>(head)) : nullptr;
    }
    // The original uses separate const and mutable slots for casts and queues.
    UserUnit* ToUserUnit();                                                    // 0xaaaf90, 0xab53c0
    const UserUnit* ToUserUnit() const;                                        // 0xaaafa0, 0xab53d0
    float DisplayScale() const;                                                // 0xaaafb0, 0xab5440
    UserCommandQueue* PrimaryQueue();                                          // 0xaaafc0, 0xab53e0
    UserCommandQueue* AlternateQueue();                                        // 0xaaafd0, 0xab53f0
    UserCommandQueue* FactoryQueue();                                          // 0xaaafe0, 0xab5400
    const UserCommandQueue* PrimaryQueue() const;                              // 0xaaaff0, 0xab5410
    const UserCommandQueue* AlternateQueue() const;                            // 0xaab000, 0xab5420
    const UserCommandQueue* FactoryQueue() const;                              // 0xaab010, 0xab5430
    bool IsResurrectable() const;                                              // 0xaab020, 0xab51c0
    bool Flag15E() const { return mFlag15E; }                                 // 0xaab050
    bool IsSelectable(const RRuleGameRules*) const;                             // 0xaab060, 0xab6b50
    bool HasCategory(const RRuleGameRules*,const char*) const;                  // 0xaacdb0
    bool HasFlag(unsigned index) const { return (mFlags>>(index&31u))&1u; }    // 0xaab030
    EntId mId{};                                                               // +0x1a8
    gpg::Vector3 mPosition{};                                                 // +0x80
    unsigned mFlags=0;                                                        // +0x60
    ELayer mLayer=LAYER_None;                                                 // +0x124
    REntityBlueprint* mBlueprint=nullptr;                                       // +0x1ac
    bool mHidden=false;                                                       // +0x1b9
    bool mBeingBuilt=false;                                                   // +0x15c, SSTIEntityVariableData +0x114
    bool mDead=false;                                                         // +0x15d
    bool mFlag15E=false;                                                      // +0x15e
    float mHealth=0,mMaxHealth=0;                                             // +0x64,+0x68
    int mLastDamageTick=-1000;                                                // +0x40
};
} // namespace Moho
