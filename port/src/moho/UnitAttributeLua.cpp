#include "UnitAttributeLua.h"
#include "AiTransportImpl.h"
#include "AniLuaInternal.h"
#include "EntityClass.h"
#include "LuaDiagnostic.h"
#include "StatValues.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "../gpg/FloatMath.h"
#include <cstdint>

namespace Moho {
namespace {
using ani_lua::Invoke;

// Indices into the float block starting at UnitAttributes +0x30.
enum Attribute : unsigned { Elevation=1,Capture=15,RepairRegen=20,DamageReduction=25,Jump=27,Teleport=28 };

template<Attribute slot> int Get(lua_State* L) {
    lua_pushnumber(L,Unit::Require(L,1)->GetAttributes().mValues[slot]);
    return 1;
}

template<Attribute slot> int Set(lua_State* L) {
    auto& unit=*Unit::Require(L,1);
    float value=LuaArgument(L,2).ToNumber();
    if constexpr (slot==DamageReduction || slot==RepairRegen)
        if (value<0) value=0;
    unit.GetAttributes().mValues[slot]=value;
    return 0;
}

int AwardExperience(lua_State* L) {                                            // 0x7c70d0
    auto* unit=Unit::Require(L,1);
    float value=LuaArgument(L,2).ToNumber();
    // The original truncates to a signed 64-bit integer, then passes its low word.
    int amount=value>=-0x1p63f && value<0x1p63f ? int(std::int64_t(value)):0;
    unit->AwardExperience(amount);
    return 0;
}

int RevertElevation(lua_State* L) {                                          // 0x7cc640
    auto& attrs=Unit::Require(L,1)->GetAttributes();
    attrs.mValues[Elevation]=gpg::LoadX87(attrs.mBlueprint->mPhysics.mElevation);
    return 0;
}

const char* StatName(lua_State* L) {
    auto* name=LuaArgument(L,2).ToString();
    if (!name) throw LuaRuntimeError("Expected a unit statistic name");
    return name;
}

int GetStat(lua_State* L) {                                                   // 0x7cee60
    auto* unit=Unit::Require(L,1);
    auto* name=StatName(L);
    LuaArgument initial(L,3);
    StatItem* item=nullptr;
    if (!initial.IsPresent() || initial.IsNil()) item=unit->FindStat(name);
    // The two numeric tag checks in the original are identical. The typed
    // accessor chooses the kind on creation and discards the default value.
    else if (initial.IsNumber()) item=unit->GetStat(name);
    else if (initial.Type()==LUA_TSTRING) item=unit->GetStringStat(name);
    if (!item) lua_pushnil(L);
    else if (!PushStatTable(L,*item)) throw LuaRuntimeError("Failed to build unit statistic table");
    return 1;
}

int SetStat(lua_State* L) {                                                   // 0x7cf180
    auto* unit=Unit::Require(L,1);
    auto* item=unit->FindStat(StatName(L));
    if (!item) throw LuaRuntimeError("Unknown unit statistic");
    LuaArgument value(L,3);
    if (value.IsNumber()) SetStatValue(*item,value.ToInteger());
    else SetStatPointer(*item,value.ToString());
    return 0;
}

int SetWorkProgress(lua_State* L) {                                          // 0x7cf3c0
    auto* unit=Unit::Require(L,1);
    unit->mUnitVariable.mUnknown2C[3]=LuaArgument(L,2).ToNumber();
    return 0;
}

int GetWorkProgress(lua_State* L) {                                          // 0x7cf530
    lua_pushnumber(L,Unit::Require(L,1)->mUnitVariable.mUnknown2C[3]);
    return 1;
}

int RevertRepairRegenRate(lua_State* L) {                                     // 0x7ca0d0
    auto& attrs=Unit::Require(L,1)->GetAttributes();
    attrs.mValues[RepairRegen]=gpg::LoadX87(attrs.mBlueprint->mDefense.mRepairRegenRate);
    return 0;
}

template<bool available> int GetSlots(lua_State* L) {
    auto* transport=Unit::Require(L,1)->mTransport;
    int count=0;
    if (transport) count=available?transport->FreeSlots():transport->StorageSlots();
    lua_pushnumber(L,float(count));
    return 1;
}

int SetNumberOfStorageSlots(lua_State* L) {                                   // 0x7d64a0
    auto* transport=Unit::Require(L,1)->mTransport;
    if (transport) {
        // The concrete transport mirrors the count into the unit attributes.
        auto* carrier=dynamic_cast<CAiTransportImpl*>(transport);
        if (!carrier) throw LuaRuntimeError("Transport does not support slot changes");
        carrier->SetStorageSlots(LuaArgument(L,2).ToInteger());
    }
    return 0;
}

const LuaBinding methods[]={
    {"GetDamageReductionMultiplier","GetDamageReductionMultiplier()",Invoke<Get<DamageReduction>>},
    {"SetDamageReductionMultiplier","SetDamageReductionMultiplier(frac) -- Set the unit damage reduction multiplier.",
        Invoke<Set<DamageReduction>>},
    {"SetCaptureRate","SetCaptureRate(newRate) -- Set the unit capture rate.",Invoke<Set<Capture>>},
    {"SetRepairRegenRate","unit:SetRepairRegenRate(rate) -- Set the repair regen rate of a unit.",Invoke<Set<RepairRegen>>},
    {"RevertRepairRegenRate","Restore repair regen rate of the unit back to blueprint spec.",Invoke<RevertRepairRegenRate>},
    {"AwardExperience","unit:AwardExperience(amount)",Invoke<AwardExperience>},
    {"SetElevation","Set the elevation of the unit",Invoke<Set<Elevation>>},
    {"RevertElevation","Revert the elevation of the unit back to the blueperint spec",Invoke<RevertElevation>},
    {"GetStat","GetStat(Name[,defaultVal])",Invoke<GetStat>},
    {"SetStat","SetStat(Name, Value)",Invoke<SetStat>},
    {"SetWorkProgress","SetWorkProgress(float)",Invoke<SetWorkProgress>},
    {"GetWorkProgress","GetWorkProgress()",Invoke<GetWorkProgress>},
    {"GetJumpRange","Unit:GetJumpRange()",Invoke<Get<Jump>>},
    {"SetJumpRange","Unit:SetJumpRange(float)",Invoke<Set<Jump>>},
    {"GetTeleportRange","Unit:GetTeleportRange()",Invoke<Get<Teleport>>},
    {"SetTeleportRange","Unit:SetTeleportRange(float)",Invoke<Set<Teleport>>},
    {"GetNumberOfStorageSlots","unit:GetNumberOfStorageSlots()",Invoke<GetSlots<false>>},
    {"GetNumberOfAvailableStorageSlots","unit:GetNumberOfAvailableStorageSlots()",Invoke<GetSlots<true>>},
    {"SetNumberOfStorageSlots","unit:SetNumberOfStorageSlots(num)",Invoke<SetNumberOfStorageSlots>},
};
} // namespace

UnitAttributeBindings::UnitAttributeBindings(LuaInitGroups& groups) {
    Unit::RegisterReflection();
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Unit",&UnitMethods()));
}
} // namespace Moho
