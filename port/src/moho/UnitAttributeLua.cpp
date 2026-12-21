#include "UnitAttributeLua.h"
#include "AiTransportImpl.h"
#include "AniLuaInternal.h"
#include "EntityClass.h"
#include "LuaDiagnostic.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

// Indices into the float block starting at UnitAttributes +0x30.
enum Attribute : unsigned { Capture=15,RepairRegen=20,DamageReduction=25,Jump=27,Teleport=28 };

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
