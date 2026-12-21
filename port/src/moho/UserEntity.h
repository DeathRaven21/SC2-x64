#pragma once
#include "STIStates.h"
#include "SimulationEnums.h"
#include "WeakObject.h"
#include "gpg/Geometry.h"

namespace Moho {
class REntityBlueprint;
class RRuleGameRules;
// UI selections refer to the UserEntity weak chain, separate from a
// simulation Entity or the secondary IUnit chain of a UserUnit.
class UserEntity : public WeakObject {
public:
    virtual ~UserEntity()=default;
    static UserEntity* FromWeakHead(WeakLink** head) {
        return head ? static_cast<UserEntity*>(reinterpret_cast<WeakObject*>(head)) : nullptr;
    }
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
    float mHealth=0,mMaxHealth=0;                                             // +0x64,+0x68
    int mLastDamageTick=-1000;                                                // +0x40
};
} // namespace Moho
