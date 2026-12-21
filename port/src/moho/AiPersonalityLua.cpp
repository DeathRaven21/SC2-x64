#include "AiPersonalityLua.h"
#include "AiPersonality.h"
#include "LuaTableInsert.h"
#include "ScriptObjectCast.h"
#include <cmath>
#include <climits>

namespace Moho {
namespace {
using Personality=CAiPersonality;

template<auto Callback> int Method(lua_State* L) {
    try {
        auto* self=RequireScriptObject<Personality>(L,1);                    // 0x67a2f0
        Callback(L,*self);
        return 1;
    } catch (const std::exception& e) { lua_pushstring(L,e.what()); }
    catch (...) { lua_pushliteral(L,"AI personality method failed"); }
    return lua_error(L);
}

template<auto Member> void Text(lua_State* L,const Personality& p) {
    lua_pushstring(L,(p.*Member).c_str());
}
void Difficulty(lua_State* L,const Personality& p) {
    lua_pushnumber(L,p.mWeight);
}

void AdjustDelay(lua_State* L,const Personality& p) {                         // 0x6772f0
    int interval=LuaArgument(L,2).ToInteger();
    int factor=LuaArgument(L,3).ToInteger();
    // The product wraps before conversion to float. FISTP rounds the
    // weighted adjustment to the nearest even integer and can overflow.
    int product=int(unsigned(interval)*unsigned(factor));
    float rounded=std::nearbyint(float(product)*(1.f-p.mWeight));
    int adjustment=rounded>=-0x1p31f && rounded<0x1p31f ? int(rounded):INT_MIN;
    lua_pushnumber(L,float(int(unsigned(interval)+unsigned(adjustment))));
}

template<auto Member,std::size_t Index> void Value(lua_State* L,const Personality& p) {
    const auto pair=(p.*Member)[Index];
    lua_pushnumber(L,(1.f-p.mWeight)*pair.first+pair.second*p.mWeight);
}

template<auto Member> void Favourites(lua_State* L,const Personality& p) {
    const auto& source=p.*Member;
    lua_createtable(L,int(source.size()),0);
    int index=0;
    for (const auto& name:source) {
        lua_pushstring(L,name.c_str());
        LuaObject object(L,-1);
        lua_pop(L,1);
        LuaTableInsert(L,object,++index);
    }
}

// Keep the original startup order and help text, including InDirect.
const LuaBinding methods[]{
    {"GetPersonalityName","CAiPersonality:GetPersonalityName()",Method<Text<&Personality::mPersonalityName>>},
    {"GetChatPersonality","CAiPersonality:GetChatPersonality()",Method<Text<&Personality::mChatPersonality>>},
    {"GetDifficulty","CAiPersonality:GetDifficulty()",Method<Difficulty>},
    {"AdjustDelay","CAiPersonality:AdjustDelay()",Method<AdjustDelay>},
    {"GetArmySize","CAiPersonality:GetArmySize()",Method<Value<&Personality::mPreferences,0>>},
    {"GetPlatoonSize","CAiPersonality:GetPlatoonSize()",Method<Value<&Personality::mPreferences,1>>},
    {"GetAttackFrequency","CAiPersonality:GetAttackFrequency()",Method<Value<&Personality::mPreferences,2>>},
    {"GetRepeatAttackFrequency","CAiPersonality:GetRepeatAttackFrequency()",Method<Value<&Personality::mPreferences,3>>},
    {"GetCounterForces","CAiPersonality:GetCounterForces()",Method<Value<&Personality::mPreferences,4>>},
    {"GetIntelGathering","CAiPersonality:GetIntelGathering()",Method<Value<&Personality::mPreferences,5>>},
    {"GetCoordinatedAttacks","CAiPersonality:GetCoordinatedAttacks()",Method<Value<&Personality::mPreferences,6>>},
    {"GetExpansionDriven","CAiPersonality:GetExpansionDriven()",Method<Value<&Personality::mPreferences,7>>},
    {"GetTechAdvancement","CAiPersonality:GetTechAdvancement()",Method<Value<&Personality::mPreferences,8>>},
    {"GetUpgradesDriven","CAiPersonality:GetUpgradesDriven()",Method<Value<&Personality::mPreferences,9>>},
    {"GetDefenseDriven","CAiPersonality:GetDefenseDriven()",Method<Value<&Personality::mPreferences,10>>},
    {"GetEconomyDriven","CAiPersonality:GetEconomyDriven()",Method<Value<&Personality::mPreferences,11>>},
    {"GetFactoryTycoon","CAiPersonality:GetFactoryTycoon()",Method<Value<&Personality::mPreferences,12>>},
    {"GetIntelBuildingTycoon","CAiPersonality:GetIntelBuildingTycoon()",Method<Value<&Personality::mPreferences,13>>},
    {"GetSuperWeaponTendency","CAiPersonality:GetSuperWeaponTendency()",Method<Value<&Personality::mPreferences,14>>},
    {"GetFavouriteStructures","CAiPersonality:GetFavouriteStructures()",Method<Favourites<&Personality::mFavouriteStructures>>},
    {"GetAirUnitsEmphasis","CAiPersonality:GetAirUnitsEmphasis()",Method<Value<&Personality::mUnitEmphasis,0>>},
    {"GetTankUnitsEmphasis","CAiPersonality:GetTankUnitsEmphasis()",Method<Value<&Personality::mUnitEmphasis,1>>},
    {"GetBotUnitsEmphasis","CAiPersonality:GetBotUnitsEmphasis()",Method<Value<&Personality::mUnitEmphasis,2>>},
    {"GetSeaUnitsEmphasis","CAiPersonality:GetSeaUnitsEmphasis()",Method<Value<&Personality::mUnitEmphasis,3>>},
    {"GetSpecialtyForcesEmphasis","CAiPersonality:GetSpecialtyForcesEmphasis()",Method<Value<&Personality::mUnitEmphasis,4>>},
    {"GetSupportUnitsEmphasis","CAiPersonality:GetSupportUnitsEmphasis()",Method<Value<&Personality::mUnitEmphasis,5>>},
    {"GetDirectDamageEmphasis","CAiPersonality:GetDirectDamageEmphasis()",Method<Value<&Personality::mUnitEmphasis,6>>},
    {"GetInDirectDamageEmphasis","CAiPersonality:GetInDirectDamageEmphasis()",Method<Value<&Personality::mUnitEmphasis,7>>},
    {"GetFavouriteUnits","CAiPersonality:GetFavouriteUnits()",Method<Favourites<&Personality::mFavouriteUnits>>},
    {"GetSurvivalEmphasis","CAiPersonality:GetSurvivalEmphasis()",Method<Value<&Personality::mBehaviour,0>>},
    {"GetTeamSupport","CAiPersonality:GetTeamSupport()",Method<Value<&Personality::mBehaviour,1>>},
    {"GetFormationUse","CAiPersonality:GetFormationUse()",Method<Value<&Personality::mBehaviour,2>>},
    {"GetTargetSpread","CAiPersonality:GetTargetSpread()",Method<Value<&Personality::mBehaviour,3>>},
    {"GetQuittingTendency","CAiPersonality:GetQuittingTendency()",Method<Value<&Personality::mBehaviour,4>>},
    {"GetChatFrequency","CAiPersonality:GetChatFrequency()",Method<Value<&Personality::mBehaviour,5>>}
};
} // namespace

AiPersonalityLuaBindings::AiPersonalityLuaBindings(LuaInitGroups& groups)
    : mClass(groups.sim,"moho.aipersonality_methods",AiPersonalityMethods(),"CAiPersonality") {
    CAiPersonality::RegisterReflection();
    for (const auto& method:methods)
        mMethods.push_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"CAiPersonality",&AiPersonalityMethods()));
}
} // namespace Moho
