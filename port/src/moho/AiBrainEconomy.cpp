#include "AiBrainLuaInternal.h"
#include "LuaDiagnostic.h"
#include "STIMap.h"

namespace Moho::ai_lua {
namespace {
EEconResource Resource(lua_State* L) {
    EEconResource value{};
    LuaSetEnum(L,gpg::REF_MakeDynamic(&value),String(L,2));
    // The enum parser also accepts arbitrary integers and bitwise unions.
    // They must not be used as array indices outside SEconValue.
    if (unsigned(value)>=3) throw LuaRuntimeError("invalid economy resource");
    return value;
}
CEconomy& Economy(CAiBrain& brain) {
    auto* economy=Army(brain).GetEconomy();
    if (!economy) throw LuaRuntimeError("army has no economy");
    return *economy;
}

enum class Mutation { Give,Storage,Take,Limit };
template<Mutation operation> int Change(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {
    auto resource=Resource(L);
    SEconValue v;
    v[resource]=LuaArgument(L,3).ToNumber();
    auto& economy=Economy(brain);
    if constexpr (operation==Mutation::Give) economy.Give(v,false);             // 0x6402d0
    if constexpr (operation==Mutation::Storage) economy.SetStorage(v);          // 0x6404a0
    if constexpr (operation==Mutation::Take) {                                // 0x640690
        auto taken=economy.Take(v);
        lua_pushnumber(L,taken[resource]);
        return 1;
    }
    if constexpr (operation==Mutation::Limit)                                 // 0x6409d0
        economy.SetMaxStorage(resource,CEconomy::StorageAmount(v[resource]));
    return 0;
}
int SetResourceSharing(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {         // 0x640880
    Economy(brain).mSharing=LuaArgument(L,2).ToBoolean();
    return 0;
}

enum class Metric { Stored,Ratio,Income,Usage,Requested,Trend };
template<Metric metric> int Query(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {
    auto resource=Resource(L);
    float result=0;
    if (auto* economy=Army(brain).GetEconomy()) {
        auto& totals=economy->mTotals;
        auto& values=totals.mValues;
        if constexpr (metric==Metric::Stored) result=values[0][resource];       // 0x6474a0
        if constexpr (metric==Metric::Ratio) {                                // 0x647640
            double max=totals.Total(resource);
            if (max>0.) result=values[0][resource]/float(max);
        }
        if constexpr (metric==Metric::Income) result=values[1][resource];       // 0x647830
        if constexpr (metric==Metric::Usage) result=values[4][resource];        // 0x6479d0
        if constexpr (metric==Metric::Requested) result=values[3][resource];    // 0x647b70
        if constexpr (metric==Metric::Trend)                                   // 0x647d10
            result=values[1][resource]-values[4][resource];
    }
    lua_pushnumber(L,result);
    return 1;
}

int GetMapWaterRatio(lua_State* L,CAiBrain& brain,AiBrainLuaHost&)      {      // 0x647ec0
    auto* map=brain.mSim ? brain.mSim->mMap : nullptr;
    if (!map) throw LuaRuntimeError("simulation has no terrain");
    lua_pushnumber(L,map->WaterRatio());
    return 1;
}
}

const LuaBinding economyChanges[5]{
    {"GiveResource","GiveResource(type,amount)",Method<Change<Mutation::Give>>},
    {"GiveStorage","GiveStorage(type,amount)",Method<Change<Mutation::Storage>>},
    {"TakeResource","taken = TakeResource(type,amount)",Method<Change<Mutation::Take>>},
    {"SetResourceSharing","SetResourceSharing(bool)",Method<SetResourceSharing>},
    {"SetMaxStorage","SetMaxStorage(type,amount)",Method<Change<Mutation::Limit>>}
};
const LuaBinding economyQueries[7]{
    {"GetEconomyStored","CAiBrain:GetEconomyStored()",Method<Query<Metric::Stored>>},
    {"GetEconomyStoredRatio","CAiBrain:GetEconomyStoredRatio()",Method<Query<Metric::Ratio>>},
    {"GetEconomyIncome","CAiBrain:GetEconomyIncome()",Method<Query<Metric::Income>>},
    {"GetEconomyUsage","CAiBrain:GetEconomyUsage()",Method<Query<Metric::Usage>>},
    {"GetEconomyRequested","CAiBrain:GetEconomyRequested()",Method<Query<Metric::Requested>>},
    {"GetEconomyTrend","CAiBrain:GetEconomyTrend()",Method<Query<Metric::Trend>>},
    {"GetMapWaterRatio","CAiBrain:GetMapWaterRatio()",Method<GetMapWaterRatio>}
};
} // namespace Moho::ai_lua
