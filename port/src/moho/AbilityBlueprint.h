#pragma once
#include "AbilityTypes.h"
#include "Blueprint.h"
#include "ResourceId.h"

namespace Moho {
class RRuleGameRules;
class RAbilityBlueprint : public RBlueprint {
public:
    RAbilityBlueprint(const std::string& name,ISpec* spec);                    // 0x547150
    ~RAbilityBlueprint() override=default;                                    // 0x547630
    gpg::RType* GetClass() const override;                                     // 0x54ee80
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x54ee40
    void PostLoad() override;                                                 // 0x547820
    bool HasCondition(EAbilityActivateConditionType) const;                    // 0x547a90

    RRuleGameRules* mRules=nullptr;  // Set by the factory after construction.
    // The original also reflects this field under the name "BlueprintId".
    RResId mResourceId;
    RAbilityBlueprintAbilityStateChange mAbilityStateChange;
    std::vector<RAbilityBlueprintActivationConditions> mActivationConditions;
    RAbilityBlueprintAI mAI;
    RAbilityBlueprintAnimations mAnimations;
    std::vector<std::string> mBuffs;
    RAbilityBlueprintEffects mEffects;
    RAbilityBlueprintNavigation mNavigation;
    RAbilityBlueprintUnitStates mUnitStates;
    RAbilityBlueprintResource mResource;
    RAbilityBlueprintWeapons mWeapons;
    RAbilityBlueprintCommands mCommands;
    EAbilityCommandType mCommandType=EACT_Immediate;
    float mActivateOnBuildProgress=0,mActivationRetriggerDelay=0,mCooldown=0,mDuration=0,mMaxRange=-1;
    EAbilityUICommandTargetType mUICommandTargetType=EAUICTT_None;
    bool mCooldownOnDeactivation=false;
    bool mDeactivateOnInterrupt=true;
    bool mInitiallyEnabled=true;
    bool mRemoveBuffsOnDeactivate=true;
    bool mRefreshUIOnActivate=false;
    bool mRefreshUIOnDeactivate=false;
    bool mShowCmdButtonWhenDisabled=false;
    bool mCanUseDuringNoRush=true;
    std::uint64_t mEnableOnActivate=0,mDisableOnActivate=0,mEnableOnDeactivate=0,mDisableOnDeactivate=0;
    std::string mRunScript="OnAbility",mScriptModule,mOrderBitmapId,mDisplayName,mActivatedDisplayName;
};

void ABILITY_RegisterReflection();
} // namespace Moho
