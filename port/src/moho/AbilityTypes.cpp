#include "AbilityTypes.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
// Each original field helper appends to a vector in declaration order.
// Finish then sorts the complete list by name. Preserve even reused labels.
struct Fields {
    gpg::RType& info;
    std::uintptr_t start;

    template<class M>
    void Add(const char* name,M& member,const char* doc) const {               // 0x54afa0..0x54b3c0
        const auto offset=reinterpret_cast<std::uintptr_t>(&member)-start;
        info.mFields.push_back({name,gpg::RTYPE_Of<M>(),int(offset),3,doc});
    }
};

void Define(Fields f,RAbilityBlueprintAI& v) {                                // 0x545200, 0x5452d0
    f.Add("DisableAttackOnActivate",v.mDisableAttackOnActivate,"Disable attacker AI on activation.");
    f.Add("EnableAttackOnDeactivate",v.mEnableAttackOnDeactivate,"Enable attacker AI on deactivation.");
    f.Add("IgnoreSteeringWhileActive",v.mIgnoreSteeringWhileActive,"Disable attacker AI on activation.");
}

void Define(Fields f,RAbilityBlueprintAnimations& v) {                        // 0x5453f0
    f.Add("OnActivate",v.mOnActivate,"Animation on ability activation");
    f.Add("OnDeactivate",v.mOnDeactivate,"Animation on ability deactivation");
}

void Define(Fields f,RAbilityBlueprintAbilityStateEvent& v) {                 // 0x545650
    f.Add("Enable",v.mEnable,"Which abilities to enable");
    f.Add("Disable",v.mDisable,"Which abilities to disable");
}

void Define(Fields f,RAbilityBlueprintAbilityStateChange& v) {                // 0x5457f0, 0x5458c0
    f.Add("OnActivate",v.mOnActivate,"Abilities to modify on this abilities activation");
    f.Add("OnDeactivate",v.mOnDeactivate,"Abilities to modify on this abilities deactivation");
    f.Add("RestoreStatesOnDeactivate",v.mRestoreStatesOnDeactivate,
          "Restore modified abilities states to original state on this ability deactivation");
}

void Define(Fields f,RAbilityBlueprintActivationConditions& v) {               // 0x5459a0
    f.Add("ConditionType",v.mConditionType,"Activation condition type");
    f.Add("UnitStateRestrictions",v.mUnitStateRestrictions,"Unit state restrictions to test when trying to activate.");
}

void Define(Fields f,RAbilityBlueprintCommandEvent& v) {                       // 0x545b60
    f.Add("Enable",v.mEnable,"Which command caps to enable");
    f.Add("Disable",v.mDisable,"Which command caps to disable");
}

void Define(Fields f,RAbilityBlueprintCommands& v) {                           // 0x545d00, 0x545dd0
    f.Add("OnActivate",v.mOnActivate,"Unit command caps to set on ability activation");
    f.Add("OnDeactivate",v.mOnDeactivate,"Unit command caps to set on ability deactivation");
    f.Add("RestoreCommandCapsOnDeactivate",v.mRestoreCommandCapsOnDeactivate,
          "Restore original unit command caps on deactivation");
    f.Add("ClearCommandQueueOnActivate",v.mClearCommandQueueOnActivate,
          "Clear the unit command queue when this ability activates");
}

void Define(Fields f,RAbilityBlueprintEffectDefinition& v) {                   // 0x545f00, 0x545fd0
    f.Add("Emitters",v.mEmitters,"List of Emitter bp's to create.");
    f.Add("Bones",v.mBones,"List of bones to create emitters on.");
    f.Add("Attached",v.mAttached,"Are these emitters attached to the unit?");
    f.Add("UseOwnerArmy",v.mUseOwnerArmy,"Do these emitters use the units army for visibility?");
    f.Add("Scale",v.mScale,"Do we have an emitter scale over-ride?");
}

void Define(Fields f,RAbilityBlueprintEffects& v) {                            // 0x546100, 0x5461d0
    f.Add("OnActivate",v.mOnActivate,"Effects created on ability activation, destroyed on ability deactivate");
    f.Add("OnDeactivate",v.mOnDeactivate,"Effects created on ability deactivation, single shot (unmanaged)");
    f.Add("RemoveEffectsOnDeactivate",v.mRemoveEffectsOnDeactivate,
          "Will created ability effects be removed OnDeactivate");
}

void Define(Fields f,RAbilityBlueprintResourceEvent& v) {                      // 0x546310, 0x5463e0
    f.Add("SourceType",v.mSourceType,"Resource type to take on ability activation");
    f.Add("SourceAmount",v.mSourceAmount,"Resource amount to take ability activation");
    f.Add("TargetType",v.mTargetType,"Resource type to give on ability deactivation");
    f.Add("TargetAmount",v.mTargetAmount,"Resource type to give ability deactivation");
}

void Define(Fields f,RAbilityBlueprintResource& v) {                           // 0x546550
    f.Add("OnActivate",v.mOnActivate,"Animation on ability activation");
    f.Add("OnDeactivate",v.mOnDeactivate,"Animation on ability deactivation");
}

void Define(Fields f,RAbilityBlueprintUnitStateEvent& v) {                     // 0x546800
    f.Add("Enable",v.mEnable,"Which unit states to enable");
    f.Add("Disable",v.mDisable,"Which unit states to disable");
}

void Define(Fields f,RAbilityBlueprintUnitStates& v) {                         // 0x5469a0
    f.Add("OnActivate",v.mOnActivate,"Unit states to set on ability activation");
    f.Add("OnDeactivate",v.mOnDeactivate,"Unit states to set on ability deactivation");
}

void Define(Fields f,RAbilityBlueprintWeaponEvent& v) {                        // 0x546cb0, 0x546d80
    f.Add("Enable",v.mEnable,"Which weapons to enable");
    f.Add("Disable",v.mDisable,"Which weapons to disable");
    f.Add("ToggleType",v.mToggleType,"Optionally toggle on or off all weapons first");
}

void Define(Fields f,RAbilityBlueprintWeapons& v) {                            // 0x546e30, 0x546f00
    f.Add("OnActivate",v.mOnActivate,"Weapons to enable on ability activation");
    f.Add("OnDeactivate",v.mOnDeactivate,"Weapons to disable on ability deactivation");
    f.Add("AttackWithWeapon",v.mAttackWithWeapon,"Use this weapon in conjunction with AttackOnActivate");
    f.Add("NewPrimaryWeapon",v.mNewPrimaryWeapon,
          "Set this weapon as the new primary weapon on activate. Original primary weapon will be restored at end of ability");
    f.Add("AttackOnActivate",v.mAttackOnActivate,"Attack command sent on activation");
    f.Add("RestoreOriginalWeaponStates",v.mRestoreOriginalWeaponStates,
          "Restore all weapons to their initial on/off state");
}

void Define(Fields f,RAbilityBlueprintNavigation& v) {                         // 0x547010
    f.Add("CollisionPushClassOverride",v.mCollisionPushClassOverride,
          "Override the unit's collision push class to this value.");
    f.Add("RestorePushClassOverride",v.mRestorePushClassOverride,"Restore the collision push class.");
}

template<class T>
struct Record final : gpg::RType {
    const char* name;
    explicit Record(const char* n) : name(n) {
        const auto descriptor=std::string(".?AV")+name+"@Moho@@";
        gpg::RTYPE_Register(&typeid(T),this,descriptor.c_str());
    }
    const char* GetName() const override { return name; }
    void Init() override {
        mSize=sizeof(T);
        T value;
        Define({*this,reinterpret_cast<std::uintptr_t>(&value)},value);
        Finish();
    }
};

template<class T>
void RegisterVector(const Record<T>& element) {
    const auto name=std::string("V")+element.name+"@Moho@@";
    const auto descriptor=".?AV?$vector@"+name+"V?$allocator@"+name+"@std@@@std@@";
    gpg::RTYPE_RegisterVector<T>(descriptor.c_str());
}

} // namespace

void ABILITY_RegisterTypes() {
    ABILITY_RegisterEnums();
    UNIT_RegisterEnums();
    gpg::RTYPE_RegisterStringVector();
    static Record<RAbilityBlueprintAI> ai("RAbilityBlueprintAI");
    static Record<RAbilityBlueprintAnimations> animations("RAbilityBlueprintAnimations");
    static Record<RAbilityBlueprintAbilityStateEvent> event("RAbilityBlueprintAbilityStateEvent");
    static Record<RAbilityBlueprintAbilityStateChange> change("RAbilityBlueprintAbilityStateChange");
    static Record<RAbilityBlueprintActivationConditions> conditions("RAbilityBlueprintActivationConditions");
    static Record<RAbilityBlueprintCommandEvent> command("RAbilityBlueprintCommandEvent");
    static Record<RAbilityBlueprintCommands> commands("RAbilityBlueprintCommands");
    static Record<RAbilityBlueprintEffectDefinition> effect("RAbilityBlueprintEffectDefinition");
    static Record<RAbilityBlueprintEffects> effects("RAbilityBlueprintEffects");
    static Record<RAbilityBlueprintResourceEvent> resourceEvent("RAbilityBlueprintResourceEvent");
    static Record<RAbilityBlueprintResource> resource("RAbilityBlueprintResource");
    static Record<RAbilityBlueprintUnitStateEvent> unitEvent("RAbilityBlueprintUnitStateEvent");
    static Record<RAbilityBlueprintUnitStates> states("RAbilityBlueprintUnitStates");
    static Record<RAbilityBlueprintWeaponEvent> weapon("RAbilityBlueprintWeaponEvent");
    static Record<RAbilityBlueprintWeapons> weapons("RAbilityBlueprintWeapons");
    static Record<RAbilityBlueprintNavigation> navigation("RAbilityBlueprintNavigation");
    RegisterVector(conditions);                                               // 0x54c3b0
    RegisterVector(effect);                                                   // 0x54c420
    RegisterVector(unitEvent);                                                // 0x54c490
}
} // namespace Moho
