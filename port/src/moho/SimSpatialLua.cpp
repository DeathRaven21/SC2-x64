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
#include <algorithm>
#include <cmath>
#include <limits>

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

float Gravity(lua_State* L) {
    // Both bindings read the override from argument five. The height
    // binding's help string lists it as the fourth argument.
    LuaArgument arg(L,5);
    float g=arg.IsPresent() && !arg.IsNil() ? arg.ToNumber()
                                            : RequireLuaSimulation(L).mPhysConstants->mGravity.y;
    return -std::fabs(g);
}

bool FlightTime(float a,float b,float c,float& time) {
    float discriminant=b*b-(c*a)*4.f;
    if (discriminant<0.f) return false;
    float root=float(draw::Sqrt(discriminant));
    float first=(root-b)/(a*2.f);
    float second=(-b-root)/(a*2.f);
    if (std::fabs(first)<=.001f && std::fabs(second)<=.001f) return false;
    time=(first<=0.f || first<second) ? second:first;
    return true;
}

int PushVelocity(lua_State* L,gpg::Vector3 v,bool valid) {
    SCR_VectorObject(L,v).PushArgument(L);
    lua_pushboolean(L,valid);
    return 2;
}

int GetDeadReckonWithSpeed(lua_State* L) {                                   // 0x89a2b0
    float speed=LuaArgument(L,1).ToNumber();
    auto launch=SCR_ReadVector3(LuaObject(L,2));
    auto target=SCR_ReadVector3(LuaObject(L,3));
    auto d=target-launch;
    float a=-(speed*speed),b=0;
    gpg::Vector3 velocity{};
    bool moving=lua_gettop(L)>=4 && !LuaArgument(L,4).IsNil();
    if (moving) {
        velocity=SCR_ReadVector3(LuaObject(L,4));
        a=velocity.x*velocity.x+velocity.z*velocity.z-speed*speed;
        b=(velocity.z*d.z+d.x*velocity.x)*2.f;
    }
    float time;
    if (!FlightTime(a,b,d.x*d.x+d.z*d.z,time)) return PushVelocity(L,{},false);
    // At 0x89a72c the game reuses a released Lua reference as the
    // prediction vector. Its X is zero and its Z is the table address
    // interpreted as a float. Keep the zero displacement without exposing
    // host address bits. Zero multiplied by infinite time still yields NaN.
    if (moving) d=(gpg::Vector3{}*time+target)-launch;
    auto limit=std::numeric_limits<float>::max();
    auto v=time==0.f ? gpg::Vector3{limit,limit,limit}:d*(1.f/time);
    v.y=((target.y-launch.y)-time*time*Gravity(L)*.5f)/time;
    return PushVelocity(L,v,true);
}

int GetFiringVelocityWithHeight(lua_State* L) {                              // 0x89a980
    auto launch=SCR_ReadVector3(LuaObject(L,1));
    auto target=SCR_ReadVector3(LuaObject(L,2));
    auto d=target-launch;
    float height=LuaArgument(L,3).ToNumber();
    // Full 3-D range, followed by a horizontal unit vector.
    float range=float(draw::Sqrt(d.DotReverse(d)));
    float rise=(std::max(target.y,launch.y)+height)-launch.y;
    float g=Gravity(L);
    // Preserve x87's post-multiply sign change, including the NaN sign.
    volatile long double down=std::sqrt((static_cast<long double>(rise)/g)*-2.L)*g;
    volatile float vertical=float(-down);
    float time;
    if (!FlightTime(g*.5f,vertical,launch.y-target.y,time)) return PushVelocity(L,{},false);
    float speed=range/time;
    d.y=0;
    draw::Normalize(d);
    return PushVelocity(L,{d.x*speed,vertical,d.z*speed},true);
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
    {"GetDeadReckonWithSpeed","GetDeadReckonWithSpeed(speed, launchPos, targetPos, [targetVelocity], [gravity])",
        Invoke<GetDeadReckonWithSpeed>},
    {"GetFiringVelocityWithHeight","GetFiringVelocityWithHeight(launchPos, targetPos, targetHeight, [gravity])",
        Invoke<GetFiringVelocityWithHeight>},
};
} // namespace

SimSpatialLuaBindings::SimSpatialLuaBindings(LuaInitGroups& groups,Sim* sim) {
    for (auto& fn:globals)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"<global>",nullptr,sim));
}
} // namespace Moho
