#include "SimSpatialLua.h"
#include "AiReconDB.h"
#include "AniLuaInternal.h"
#include "BuildOccupancy.h"
#include "LuaVectors.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimLuaContext.h"
#include "Unit.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

gpg::Rect2f Rect(lua_State* L) {
    if (lua_gettop(L)==1) return SCR_ReadRect(LuaObject(L,1));
    return {LuaArgument(L,1).ToNumber(),LuaArgument(L,2).ToNumber(),
            LuaArgument(L,3).ToNumber(),LuaArgument(L,4).ToNumber()};
}

template<unsigned flags> int InRect(lua_State* L) {                          // 0x894c10, 0x894fe0, 0x895420
    auto* grid=RequireLuaSimulation(L).mOccupancy;
    auto area=SpatialArea::FromRect(Rect(L));
    gpg::fastvector_n<Entity*,20> entities;
    if (grid) grid->QueryArea(area,flags,entities);
    // Only an empty broad-phase query returns nil. The unit cast below
    // can discard all of a nonempty result and leave an empty table.
    if (entities.empty()) {
        lua_pushnil(L);
        return 1;
    }
    lua_createtable(L,int(entities.size()),0);
    int index=1;
    for (auto* entity:entities) {
        if constexpr (flags==0x100) {
            auto* unit=entity ? entity->AsUnit():nullptr;
            if (!unit) continue;
            if (!unit->GetLuaObject().PushArgument(L).IsPresent()) lua_pushnil(L);
        } else if (!entity || !entity->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
        lua_rawseti(L,-2,index++);
    }
    return 1;
}

int FlushIntelInRect(lua_State* L) {                                         // 0x897120
    auto& armies=RequireLuaSimulation(L).mArmies;
    gpg::Rect2i area{LuaArgument(L,1).ToInteger(),LuaArgument(L,2).ToInteger(),
                     LuaArgument(L,3).ToInteger(),LuaArgument(L,4).ToInteger()};
    const auto count=armies.size();
    for (std::size_t i=0;i<count && i<armies.size();++i) {
        auto* recon=armies[i] ? armies[i]->GetRecon():nullptr;
        if (recon) recon->ClearArea(area);
    }
    return 0;
}

const LuaBinding globals[]={
    {"GetEntitiesInRect","Return the enitities inside the given rectangle",Invoke<InRect<0xf00>>},
    {"GetUnitsInRect","Return the units inside the given rectangle",Invoke<InRect<0x100>>},
    {"GetReclaimablesInRect","Return the reclamable things inside the given rectangle",Invoke<InRect<0x300>>},
    {"FlushIntelInRect","FlushIntelInRect( minX, minZ, maxX, maxZ )",Invoke<FlushIntelInRect>},
};
} // namespace

SimSpatialLuaBindings::SimSpatialLuaBindings(LuaInitGroups& groups,Sim* sim) {
    for (auto& fn:globals)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"<global>",nullptr,sim));
}
} // namespace Moho
