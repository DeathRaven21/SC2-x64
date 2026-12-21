#pragma once
#include "AbilityEnums.h"
#include "UnitEnums.h"
#include <cstdint>
#include <string>
#include <vector>

namespace Moho {

// Reflected subrecords of RAbilityBlueprint. The records remain distinct
// types even when they have identical storage, e.g. the two state events.
struct RAbilityBlueprintAI {                                                  // 0x545190
    bool mDisableAttackOnActivate=false;
    bool mEnableAttackOnDeactivate=false;
    bool mIgnoreSteeringWhileActive=false;
};

struct RAbilityBlueprintAnimations {                                          // 0x545330
    std::string mOnActivate,mOnDeactivate;
};

struct RAbilityBlueprintAbilityStateEvent {                                   // 0x545350
    std::vector<std::string> mEnable,mDisable;
};

struct RAbilityBlueprintAbilityStateChange {                                  // 0x545530
    RAbilityBlueprintAbilityStateEvent mOnActivate,mOnDeactivate;
    bool mRestoreStatesOnDeactivate=false;
};

struct RAbilityBlueprintActivationConditions {                                // 0x545920
    EAbilityActivateConditionType mConditionType=EAACT_None;
    std::vector<std::string> mUnitStateRestrictions;
    std::uint64_t mUnitStateMask=0;   // Computed by PostLoad, absent from the reflected fields.
};

struct RAbilityBlueprintCommandEvent {                                        // 0x546690
    ERuleBPUnitCommandCaps mEnable{},mDisable{};
};

struct RAbilityBlueprintCommands {                                            // 0x545ae0
    RAbilityBlueprintCommandEvent mOnActivate,mOnDeactivate;
    bool mRestoreCommandCapsOnDeactivate=false;
    bool mClearCommandQueueOnActivate=false;
};

struct RAbilityBlueprintEffectDefinition {                                    // 0x545e40
    float mScale=1.0f;
    std::vector<std::string> mBones,mEmitters;
    bool mAttached=true;
    bool mUseOwnerArmy=true;
};

struct RAbilityBlueprintEffects {                                             // 0x546050
    std::vector<RAbilityBlueprintEffectDefinition> mOnActivate,mOnDeactivate;
    bool mRemoveEffectsOnDeactivate=true;
};

struct RAbilityBlueprintResourceEvent {                                       // 0x546230
    float mSourceAmount=0,mTargetAmount=0;
    std::string mSourceType,mTargetType;
};

struct RAbilityBlueprintResource {                                            // 0x546450
    RAbilityBlueprintResourceEvent mOnActivate,mOnDeactivate;
};

struct RAbilityBlueprintUnitStateEvent {                                      // 0x5466a0
    std::vector<std::string> mEnable,mDisable;
};

struct RAbilityBlueprintUnitStates {                                          // 0x5466e0
    RAbilityBlueprintUnitStateEvent mOnActivate,mOnDeactivate;
};

struct RAbilityBlueprintWeaponEvent {                                         // 0x546ae0
    std::vector<std::string> mEnable,mDisable;
    EAbilityWeaponToggleType mToggleType=EAWTT_None;
};

struct RAbilityBlueprintWeapons {                                             // 0x546b30
    RAbilityBlueprintWeaponEvent mOnActivate,mOnDeactivate;
    std::string mAttackWithWeapon,mNewPrimaryWeapon;
    bool mAttackOnActivate=false;
    bool mRestoreOriginalWeaponStates=false;
};

struct RAbilityBlueprintNavigation {                                          // 0x546fa0
    int mCollisionPushClassOverride=0;
    bool mRestorePushClassOverride=true;
};

void ABILITY_RegisterTypes();                                                 // 0x1068110..0x10682f0, 0x10683a0..0x10683e0
} // namespace Moho
