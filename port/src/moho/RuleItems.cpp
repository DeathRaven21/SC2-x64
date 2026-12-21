#include "RuleBindings.h"
#include "RuleEntry.h"
#include "AbilityBlueprint.h"
#include "AnimBlueprint.h"
#include "AnimTreeBlueprint.h"
#include "CostumeBlueprint.h"
#include "PlatoonBlueprint.h"
#include "VendorBlueprint.h"

namespace Moho {
namespace {
void Vendor(RRuleGameRulesImpl& rules,lua_State* L) { // 0x5adbc0
    RuleEntry(rules,L).Apply(rules.mVendors,"Initializing vendor blueprint for [%s]");
}
void VendorCostumeItem(RRuleGameRulesImpl& rules,lua_State* L) { // 0x5ae050
    RuleEntry(rules,L).Apply(rules.mVendorCostumeItems,"Initializing vendor costume item blueprint for [%s]");
}
void VendorWeaponItem(RRuleGameRulesImpl& rules,lua_State* L) { // 0x5ae4e0
    RuleEntry(rules,L).Apply(rules.mVendorWeaponItems,"Initializing vendor weapon item blueprint for [%s]");
}
void Ability(RRuleGameRulesImpl& rules,lua_State* L) { // 0x5aeb80
    RuleEntry(rules,L).Apply(rules.mAbilities,"Initializing ability blueprint for %s");
}
void Platoon(RRuleGameRulesImpl& rules,lua_State* L) { // 0x5afe40
    RuleEntry(rules,L).Apply(rules.mPlatoons,"Initializing platoon blueprint for %s");
}
void AnimTree(RRuleGameRulesImpl& rules,lua_State* L) { // 0x5b1090
    RuleEntry(rules,L).Apply(rules.mAnimTrees,"Initializing animtree blueprint for %s");
}
void RawAnim(RRuleGameRulesImpl& rules,lua_State* L) { // 0x5b1520
    RuleEntry(rules,L).Apply(rules.mRawAnims,"Initializing raw anim blueprint for %s");
}
void AnimPack(RRuleGameRulesImpl& rules,lua_State* L) { // 0x5b19b0
    RuleEntry(rules,L).Apply(rules.mAnimPacks,"Initializing anim pack for %s");
}
void Costume(RRuleGameRulesImpl& rules,lua_State* L) { // 0x5b2680
    RuleEntry(rules,L).Apply(rules.mCostumes,"Initializing anim pack for %s");
}
void CostumeSet(RRuleGameRulesImpl& rules,lua_State* L) { // 0x5b2b10
    RuleEntry(rules,L).Apply(rules.mCostumeSets,"Initializing anim pack for %s");
}
}

const LuaBinding RuleItemBindings[10]{
    {"RegisterVendorBlueprint",
     "VendorBlueprint { spec } - define a vendor",RuleBinding<Vendor>},
    {"RegisterVendorCostumeItemBlueprint",
     "VendorCostumeItemBlueprint { spec } - define a vendor costume item",RuleBinding<VendorCostumeItem>},
    {"RegisterVendorWeaponItemBlueprint",
     "VendorWeaponItemBlueprint { spec } - define a vendor costume item",RuleBinding<VendorWeaponItem>},
    {"RegisterAbilityBlueprint",
     "AbilityBlueprint { spec } - define ability properties ",RuleBinding<Ability>},
    {"RegisterPlatoonBlueprint",
     "RegisterPlatoonBlueprint { spec } - define platoon properties ",RuleBinding<Platoon>},
    {"RegisterAnimTreeBlueprint",
     "RegisterAnimTreeBlueprint { spec } - define animtree properties ",RuleBinding<AnimTree>},
    {"RegisterRawAnimBlueprint",
     "RegisterRawAnimBlueprint { spec } - define RawAnim properties",RuleBinding<RawAnim>},
    {"RegisterAnimPackBlueprint",
     "RegisterAnimPackBlueprint { spec } - define AnimPack properties",RuleBinding<AnimPack>},
    {"RegisterEntityCostumeBlueprint",
     "RegisterCostumeBlueprint { spec } - define Costume properties",RuleBinding<Costume>},
    {"RegisterEntityCostumeSetBlueprint",
     "RegisterCostumeSetBlueprint { spec } - define CostumeSet properties",RuleBinding<CostumeSet>}
};

void RegisterRuleItems(lua_State* state) {
    VENDOR_RegisterReflection();
    ABILITY_RegisterReflection();
    PLATOON_RegisterReflection();
    ANIM_RegisterReflection();
    ANIMTREE_RegisterReflection();
    COSTUME_RegisterReflection();
    RegisterLuaBindings(state,RuleItemBindings,10,nullptr);
}
} // namespace Moho
