#include "SimSpatialLua.h"
#include "AiReconDB.h"
#include "AniLuaInternal.h"
#include "BuildOccupancy.h"
#include "DebugDraw.h"
#include "GameSort.h"
#include "LuaTable.h"
#include "LuaVectors.h"
#include "ScriptColor.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimLuaContext.h"
#include "Unit.h"

namespace Moho {
void SortEntitiesByDistanceXZ(Entity** first,Entity** last,gpg::Vector3 position,int budget) {
    auto distance=[position](const Entity* entity) {
        const auto& p=entity->mVariable.mTransform28.position;
        float dx=p.x-position.x,dz=p.z-position.z;
        return dx*dx+dz*dz;
    };
    GameSort(first,last,budget,[distance](const Entity* a,const Entity* b) {
        return distance(a)<distance(b);
    });
}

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

template<bool pop> int DrawLine(lua_State* L) {                               // 0x898810, 0x898af0
    auto& draw=RequireLuaSimulation(L).PendingDraw();
    auto start=SCR_ReadVector3(LuaObject(L,1));
    auto end=SCR_ReadVector3(LuaObject(L,2));
    auto color=SCR_Color(LuaObject(L,3));
    draw.lines.push_back({start,end,color,color});
    if constexpr (pop) {
        // Back up two units from the target. The sum of squares is rounded
        // to float, but the division and component scaling use the x87 result.
        auto v=start-end;
        float n=v.z*v.z+v.y*v.y+v.x*v.x;
        if (n>0.f) {
            double scale=2.0/draw::Sqrt(n);
            v={float(v.x*scale),float(v.y*scale),float(v.z*scale)};
        }
        draw.Circle(end+v,{0,1,0},1.f,color,8);
    }
    return 0;
}

int DrawCircle(lua_State* L) {                                                // 0x898ec0
    auto& draw=RequireLuaSimulation(L).PendingDraw();
    auto color=SCR_Color(LuaObject(L,3));
    float radius=LuaArgument(L,2).ToNumber();
    draw.Circle(SCR_ReadVector3(LuaObject(L,1)),{0,1,0},radius,color,8);
    return 0;
}

int SortEntities(lua_State* L) {                                             // 0x899f40
    auto position=SCR_ReadVector3(LuaObject(L,1));
    gpg::fastvector_n<Entity*,20> list;
    for (LuaTableIterator it(LuaObject(L,2));it;++it) {
        it.Value().PushArgument(L);
        auto* e=Entity::Require(L,-1);
        lua_pop(L,1);
        if (e && !e->mUnknown1A1 && !e->mVariable.mUnknown115)
            list.InsertRange(list.end(),&e,&e+1);
    }
    SortEntitiesByDistanceXZ(list.begin(),list.end(),position,int(list.size()));
    lua_createtable(L,int(list.size()),0);                                     // 0x89b620
    int index=1;
    for (auto* e:list) {
        if (!e->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
        lua_rawseti(L,-2,index++);
    }
    return 1;
}

const LuaBinding globals[]={
    {"GetEntitiesInRect","Return the enitities inside the given rectangle",Invoke<InRect<0xf00>>},
    {"GetUnitsInRect","Return the units inside the given rectangle",Invoke<InRect<0x100>>},
    {"GetReclaimablesInRect","Return the reclamable things inside the given rectangle",Invoke<InRect<0x300>>},
    {"FlushIntelInRect","FlushIntelInRect( minX, minZ, maxX, maxZ )",Invoke<FlushIntelInRect>},
    {"DrawLine","Draw a 3d line from a to b with color c",Invoke<DrawLine<false>>},
    {"DrawLinePop","Draw a 3d line from a to b with color c with a circle at the end of the target line",
        Invoke<DrawLine<true>>},
    {"DrawCircle","Draw a 3d circle at a with size s and color c",Invoke<DrawCircle>},
    {"SortEntitiesByDistanceXZ","SortEntitiesByDistanceXZ(pos,entList)",Invoke<SortEntities>},
};
} // namespace

SimSpatialLuaBindings::SimSpatialLuaBindings(LuaInitGroups& groups,Sim* sim) {
    for (auto& fn:globals)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"<global>",nullptr,sim));
}
} // namespace Moho
