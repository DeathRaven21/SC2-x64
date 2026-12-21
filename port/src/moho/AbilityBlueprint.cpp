#include "AbilityBlueprint.h"
#include "GameRules.h"
#include <cstddef>

namespace Moho {
namespace {
void AddStates(std::uint64_t& mask,const std::vector<std::string>& names) {
    for (const auto& name:names) {
        EUnitState state{};
        auto ref=gpg::REF_Make(&state);                                        // 0x54b420
        if (!ref.mType->SetLexical(ref,name.c_str())) continue;
        // __allshl at 0xfbff00 takes CL and returns zero for shifts >= 64.
        const auto bit=static_cast<unsigned char>(state);
        if (bit<64) mask|=std::uint64_t(1)<<bit;
    }
}

struct AbilityInfo final : gpg::RType {
    AbilityInfo() {                                                           // 0x547ae0
        gpg::RTYPE_Register(&typeid(RAbilityBlueprint),this,".?AVRAbilityBlueprint@Moho@@");
    }
    const char* GetName() const override { return "RAbilityBlueprint"; }       // 0x547b70
    void Init() override {                                                     // 0x547b40
        mSize=sizeof(RAbilityBlueprint);
        auto* base=gpg::RTYPE_Of<RBlueprint>();
        AddBase({base->GetName(),base,0});                                    // 0x54b5c0
        Define();
        Finish();
    }

    // Keep registration order. The base also declares BlueprintId, with
    // string storage, which makes equal-key order visible in script I/O.
    void Define() {                                                           // 0x547c20, 0x54b620..0x54baa0
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
#define ABILITY_FIELD(label,member,doc) \
        mFields.push_back({label,gpg::RTYPE_Of<decltype(RAbilityBlueprint::member)>(), \
                           offsetof(RAbilityBlueprint,member),3,doc})
        ABILITY_FIELD("BlueprintId",mResourceId,"Blueprint ID");
        ABILITY_FIELD("AbilityStateChange",mAbilityStateChange,"Ability state changes");
        ABILITY_FIELD("ActivatedDisplayName",mActivatedDisplayName,"Name displayed when activated");
        ABILITY_FIELD("ActivationConditions",mActivationConditions,"Ability Activation conditions");
        ABILITY_FIELD("AI",mAI,"AI");
        ABILITY_FIELD("Animations",mAnimations,"Animations");
        ABILITY_FIELD("Buffs",mBuffs,"Buffs");
        ABILITY_FIELD("Commands",mCommands,"Commands");
        ABILITY_FIELD("Effects",mEffects,"Effects");
        ABILITY_FIELD("Navigation",mNavigation,"Navigation specific ability modifications");
        ABILITY_FIELD("Resource",mResource,"Resource");
        ABILITY_FIELD("UnitStates",mUnitStates,"Unit States modified on ability events");
        ABILITY_FIELD("Weapons",mWeapons,"Weapons (by label), enabled/disabled on ability events");
        ABILITY_FIELD("ActivateOnBuildProgress",mActivateOnBuildProgress,
                      "For build progress activation percentage, how much build progress is required before activating");
        ABILITY_FIELD("ActivationRetriggerDelay",mActivationRetriggerDelay,
                      "After activation, how much time needs to pass before retriggering.");
        ABILITY_FIELD("CanUseDuringNoRush",mCanUseDuringNoRush,"Can this ability be used while No Rush is active.");
        ABILITY_FIELD("CommandType",mCommandType,"Command Type");
        ABILITY_FIELD("Cooldown",mCooldown,"Cooldown time after activation at which the ability can be used again");
        ABILITY_FIELD("CooldownOnDeactivation",mCooldownOnDeactivation,"Cooldown should be measured from deactivation");
        ABILITY_FIELD("DeactivateOnInterrupt",mDeactivateOnInterrupt,"On ability interrupt, does this ability deactivate?");
        ABILITY_FIELD("DisplayName",mDisplayName,"DisplayName for ability");
        ABILITY_FIELD("Duration",mDuration,"Duration this ability will be active before deactivating");
        ABILITY_FIELD("MaxRange",mMaxRange,"Maximum range unit can be from destination to use this ability");
        ABILITY_FIELD("InitiallyEnabled",mInitiallyEnabled,"Is this ability initially usable by the unit when the unit is created");
        ABILITY_FIELD("OrderBitmapId",mOrderBitmapId,"UI Order Bitmap Id");
        ABILITY_FIELD("RefreshUIOnActivate",mRefreshUIOnActivate,"At the end of activation, force the UI to refresh.");
        ABILITY_FIELD("RefreshUIOnDeactivate",mRefreshUIOnDeactivate,"At the end of deactivation, force the UI to refresh.");
        ABILITY_FIELD("RemoveBuffsOnDeactivate",mRemoveBuffsOnDeactivate,"Will created ability buffs be removed OnDeactivate");
        ABILITY_FIELD("RunScript",mRunScript,"Lua runscript function on ability events");
        ABILITY_FIELD("ScriptModule",mScriptModule,"Lua runscript function separately stored from unit on ability events");
        ABILITY_FIELD("ShowCmdButtonWhenDisabled",mShowCmdButtonWhenDisabled,
                      "Show the UI Command button even when the ability is disabled.");
        ABILITY_FIELD("UICommandTargetType",mUICommandTargetType,"UI Targetting type");
#undef ABILITY_FIELD
#pragma clang diagnostic pop
    }
};
} // namespace

void ABILITY_RegisterReflection() {
    BLUEPRINT_RegisterReflection();
    RegisterResourceId();
    ABILITY_RegisterTypes();
    static AbilityInfo type;                                                   // 0x1068310
    RegisterBlueprintArchive<RAbilityBlueprint,&RRuleGameRules::FindAbility,false,
        &RAbilityBlueprint::mRules,&RAbilityBlueprint::mResourceId>();          // 0x1068330, 0x1068360
}

RAbilityBlueprint::RAbilityBlueprint(const std::string& name,ISpec* spec)
    : RBlueprint(name,spec),mDisplayName(name.c_str()) {}

gpg::RType* RAbilityBlueprint::GetClass() const { return gpg::RTYPE_Of<RAbilityBlueprint>(); }
gpg::RRef RAbilityBlueprint::GetDerivedObjectRef() { return {this,GetClass()}; }

void RAbilityBlueprint::PostLoad() {
    AddStates(mEnableOnActivate,mUnitStates.mOnActivate.mEnable);
    AddStates(mDisableOnActivate,mUnitStates.mOnActivate.mDisable);
    AddStates(mEnableOnDeactivate,mUnitStates.mOnDeactivate.mEnable);
    AddStates(mDisableOnDeactivate,mUnitStates.mOnDeactivate.mDisable);
    for (auto& condition:mActivationConditions)
        AddStates(condition.mUnitStateMask,condition.mUnitStateRestrictions);
}

bool RAbilityBlueprint::HasCondition(EAbilityActivateConditionType type) const {
    for (const auto& condition:mActivationConditions)
        if (condition.mConditionType==type) return true;
    return false;
}
} // namespace Moho
