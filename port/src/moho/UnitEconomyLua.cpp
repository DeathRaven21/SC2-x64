#include "UnitEconomyLua.h"
#include "AniLuaInternal.h"
#include "Economy.h"
#include "EntityClass.h"
#include "LuaDiagnostic.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitEconomy.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

enum Rate : unsigned {
    UseEnergy=9,UseMass=10,GenerateEnergy=11,GenerateMass=12,GenerateResearch=13,
    BuildRate=14,RepairRate=16,RepairRadius=17,RepairDistance=18,CaptureDistance=19,
    EnergyMultiplier=21,MassMultiplier=22,BuildTime=23
};

template<bool consumption> int Activate(lua_State* L) {
    // A stale shell can yield a null pointer at 0x64e6d0. Reject it before
    // the activation methods dereference their receiver.
    auto* unit=Unit::Require(L,1);
    bool active=LuaArgument(L,2).ToBoolean();
    if constexpr (consumption) SetUnitConsumption(*unit,active);
    else SetUnitProduction(*unit,active);
    // Both functions return the last existing argument without pushing one.
    return 1;
}

template<unsigned state> int SetState(lua_State* L) {
    auto& bits=Unit::Require(L,1)->mUnitVariable.mUnknown20;
    if (LuaArgument(L,2).ToBoolean()) bits|=1ll<<state;
    else bits&=~(1ll<<state);
    return 0;
}

float NonNegative(lua_State* L,int index) {
    float value=LuaArgument(L,index).ToNumber();
    return value<0 ? 0.f:value;
}

template<Rate slot> int SetRate(lua_State* L) {
    auto* unit=Unit::Require(L,1);
    float value=NonNegative(L,2);
    unit->GetAttributes().mValues[slot]=value;
    if constexpr (slot==UseEnergy || slot==UseMass)
        if (unit->mEconomy.mConsumptionActive) SetUnitConsumption(*unit,true);
    return 0;
}

template<Rate slot> int GetRate(lua_State* L) {
    auto* unit=Unit::Require(L,1);
    lua_pushnumber(L,unit->GetAttributes().mValues[slot]);
    return 1;
}

int GetConsumed(lua_State* L) {
    auto* unit=Unit::Require(L,1);
    lua_pushnumber(L,gpg::LoadX87(unit->mEconomy.mConsumptionFraction));
    return 1;
}

int SetCostMultiplier(lua_State* L) {
    auto* unit=Unit::Require(L,1);
    EEconResource type{};
    auto* text=LuaArgument(L,2).ToString();
    LuaSetEnum(L,gpg::REF_MakeDynamic(&type),text?text:"");
    float value=NonNegative(L,3);
    if (type==ECON_ENERGY) unit->GetAttributes().mValues[EnergyMultiplier]=value;
    else if (type==ECON_MASS) unit->GetAttributes().mValues[MassMultiplier]=value;
    return 0;
}

template<Rate slot> int Revert(lua_State* L) {
    auto& attributes=Unit::Require(L,1)->GetAttributes();
    auto& bp=*attributes.mBlueprint;
    float value;
    if constexpr (slot==RepairRate) value=bp.mEconomy.mRepairRate;
    else if constexpr (slot==RepairRadius) value=bp.mBuild.mRepairScanRadius;
    else if constexpr (slot==RepairDistance) value=bp.mBuild.mMaxRepairDistance;
    else value=bp.mEconomy.mMaxCaptureDistance;
    attributes.mValues[slot]=gpg::LoadX87(value);
    return 0;
}

const LuaBinding methods[]={
    {"SetConsumptionActive","Unit:SetConsumptionActive(flag)",
        Invoke<Activate<true>>}, // 0x7c5460
    {"SetProductionActive","Unit:SetProductionActive(flag)",
        Invoke<Activate<false>>}, // 0x7c55b0
    {"SetBusy","SetBusy(unit, flag)",
        Invoke<SetState<UNITSTATE_Busy>>}, // 0x7c5710
    {"SetBlockCommandQueue","SetBlockCommandQueue(unit, flag)",
        Invoke<SetState<UNITSTATE_BlockCommandQueue>>}, // 0x7c5890
    {"SetBuildRate","unit:SetBuildRate(frac) -- Set the build rate of a unit: what fraction of target unit it builds per second.",
        Invoke<SetRate<BuildRate>>}, // 0x7ca210
    {"GetBuildRate","unit:GetBuildRate() -- returns the build rate of a unit: what fraction of target unit it builds per second.",
        Invoke<GetRate<BuildRate>>}, // 0x7ca3a0
    {"SetBuildCostMultiplier","unit:SetBuildCostMultiplier(type, multiplier) -- Set the unit build cost multiplier.",
        Invoke<SetCostMultiplier>}, // 0x7ca4f0
    {"SetBuildTimeMultiplier","unit:SetBuildTimeMultiplier(multiplier) -- Set the unit build cost multiplier.",
        Invoke<SetRate<BuildTime>>}, // 0x7ca6e0
    {"GetBuildTimeMultiplier","unit:GetBuildTimeMultiplier() -- Get the unit build cost multiplier.",
        Invoke<GetRate<BuildTime>>}, // 0x7ca870
    {"SetConsumptionPerSecondEnergy","unit:SetConsumptionPerSecondEnergy(value) -- Set the consumption of energy of a unit",
        Invoke<SetRate<UseEnergy>>}, // 0x7ca9d0
    {"SetConsumptionPerSecondMass","Set the consumption of mass of the unit",
        Invoke<SetRate<UseMass>>}, // 0x7cab70
    {"SetProductionPerSecondEnergy","Set the production of energy of the unit",
        Invoke<SetRate<GenerateEnergy>>}, // 0x7cad10
    {"SetProductionPerSecondMass","Set the production of mass of the unit",
        Invoke<SetRate<GenerateMass>>}, // 0x7caea0
    {"SetProductionPerSecondResearch","Set the production of research of the unit",
        Invoke<SetRate<GenerateResearch>>}, // 0x7cb030
    {"GetConsumptionPerSecondEnergy","Get the consumption of energy of the unit",
        Invoke<GetRate<UseEnergy>>}, // 0x7cb1c0
    {"GetConsumptionPerSecondMass","Get the consumption of mass of the unit",
        Invoke<GetRate<UseMass>>}, // 0x7cb310
    {"GetProductionPerSecondEnergy","Get the production of energy of the unit",
        Invoke<GetRate<GenerateEnergy>>}, // 0x7cb460
    {"GetProductionPerSecondMass","Get the production of mass of the unit",
        Invoke<GetRate<GenerateMass>>}, // 0x7cb5b0
    {"GetProductionPerSecondResearch","Get the production of research of the unit",
        Invoke<GetRate<GenerateResearch>>}, // 0x7cb700
    {"GetResourceConsumed","Return the fraction of requested resources this unit consumed last tick. Normally 1, but can be fractional if economy is struggling.",
        Invoke<GetConsumed>}, // 0x7cb850
    {"SetRepairRate","unit:SetRepairRate(rate) -- Set the repair rate of a unit.",
        Invoke<SetRate<RepairRate>>}, // 0x7cb990
    {"RevertRepairRate","Restore repair rate of the unit back to blueprint spec.",
        Invoke<Revert<RepairRate>>}, // 0x7cbb20
    {"SetRepairScanRadius","unit:SetRepairScanRadius(radius) -- Set the max scan distance to find a valid repair target.",
        Invoke<SetRate<RepairRadius>>}, // 0x7cbc60
    {"RevertRepairScanRadius","Restore repair scan radius of the unit back to blueprint spec.",
        Invoke<Revert<RepairRadius>>}, // 0x7cbdf0
    {"SetMaxRepairDistance","unit:SetMaxRepairDistance(radius) -- Set the repair max distance that the unit can be before repairing.",
        Invoke<SetRate<RepairDistance>>}, // 0x7cbf30
    {"RevertMaxRepairDistance","Restore repair max distance of the unit back to blueprint spec.",
        Invoke<Revert<RepairDistance>>}, // 0x7cc0c0
    {"SetMaxCaptureDistance","unit:SetMaxCaptureDistance(radius) -- Set the capture max distance that the unit can be before being captured.",
        Invoke<SetRate<CaptureDistance>>}, // 0x7cc200
    {"RevertMaxCaptureDistance","Restore capture max distance of the unit back to blueprint spec.",
        Invoke<Revert<CaptureDistance>>}, // 0x7cc390
};
} // namespace

UnitEconomyBindings::UnitEconomyBindings(LuaInitGroups& groups) {
    Unit::RegisterReflection();
    ECON_RegisterReflection();
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Unit",&UnitMethods()));
}
} // namespace Moho
