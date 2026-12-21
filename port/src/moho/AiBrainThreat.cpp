#include "AiBrainLuaInternal.h"
#include "InfluenceMap.h"
#include "DrawBox.h"
#include "Frustum.h"
#include "HeightMap.h"
#include "STIMap.h"
#include "LuaDiagnostic.h"
#include "LuaTableInsert.h"
#include "LuaVectors.h"
#include <algorithm>
#include <cstring>

namespace Moho::ai_lua {
namespace {
CInfluenceMap& Map(CAiBrain& brain) {
    auto* map=Army(brain).GetInfluenceMap();
    if (!map) throw LuaRuntimeError("army has no influence map");
    return *map;
}

int ArmyIndex(lua_State* L,int i) {
    return int(unsigned(LuaArgument(L,i).ToInteger())-1u);
}
EThreatType ThreatType(lua_State* L,int i) {                                  // 0x64f1b0
    EThreatType type=THREATTYPE_Overall;
    if (lua_gettop(L)>=i) LuaSetEnum(L,gpg::REF_MakeDynamic(&type),String(L,i));
    return type;
}
struct Options {
    bool limit;
    EThreatType type;
    int army;
    Options(lua_State* L,int first)
        : limit(LuaArgument(L,first).ToBoolean()),type(ThreatType(L,first+1)),
          army(lua_gettop(L)>=first+2 ? ArmyIndex(L,first+2):-1) {}
};

int AssignThreatAtPosition(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {       // 0x649d50
    int army=ArmyIndex(L,2);
    auto point=SCR_ReadVector3(LuaObject(L,3));
    auto amount=std::int16_t(LuaArgument(L,4).ToInteger());
    float decay=lua_gettop(L)>=5 ? std::clamp(LuaArgument(L,5).ToNumber(),0.f,1.f):-1.f;
    auto type=ThreatType(L,6);
    Map(brain).Assign(army,point,type,amount,decay);
    return 0;
}

int GetThreatAtPosition(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {          // 0x64a060
    auto point=SCR_ReadVector3(LuaObject(L,2));
    int ring=LuaArgument(L,3).ToInteger();
    Options q(L,4);
    lua_pushnumber(L,Map(brain).ThreatAt(point,ring,q.limit,q.type,q.army));
    return 1;
}

int GetThreatBetweenPositions(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {    // 0x64a360
    auto p=SCR_ReadVector3(LuaObject(L,2));
    auto to=SCR_ReadVector3(LuaObject(L,3));
    Options q(L,4);
    lua_pushnumber(L,Map(brain).ThreatBetween(p,to,q.limit,q.type,q.army));
    return 1;
}

int GetHighestThreatPosition(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {     // 0x64a690
    int ring=LuaArgument(L,2).ToInteger();
    Options q(L,3);
    auto sample=Map(brain).HighestThreat(ring,q.limit,q.type,q.army);
    Push(L,SCR_VectorObject(L,sample.mPosition));
    lua_pushnumber(L,sample.mThreat);
    return 2;
}

int GetThreatsAroundPosition(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {     // 0x64a960
    auto point=SCR_ReadVector3(LuaObject(L,2));
    int ring=LuaArgument(L,3).ToInteger();
    Options q(L,4);
    std::vector<ThreatSample> samples;
    Map(brain).ThreatsAround(samples,point,ring,q.limit,q.type,q.army);
    lua_createtable(L,int(samples.size()),0);
    for (auto& sample:samples) {
        lua_createtable(L,3,0);
        lua_pushnumber(L,sample.mPosition.x); lua_rawseti(L,-2,1);
        lua_pushnumber(L,sample.mPosition.z); lua_rawseti(L,-2,2);
        lua_pushnumber(L,sample.mThreat); lua_rawseti(L,-2,3);
        LuaObject row(L,-1);
        lua_pop(L,1);
        LuaTableInsert(L,row);
    }
    return 1;
}
bool Blocked(const HeightMap& terrain,gpg::Vector3 from,gpg::Vector3 to,bool direct) {
    auto [center,direction,extent]=draw::Segment3f::Between(from,to);
    draw::Ray ray{center-direction*extent,direction,0.f,extent*2.f};
    draw::Point2 times{};
    if (!HasCoordinates(terrain.Intersect(ray,&times))) return false;
    auto delta=from-to;
    float xx=delta.x*delta.x,yy=delta.y*delta.y,zz=delta.z*delta.z;
    if (direct) return draw::Sqrt((xx+zz)+yy)>=times.x;
    return float(draw::Sqrt((zz+yy)+xx))>=times.x;
}

int CheckBlockingTerrain(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {        // 0x64adc0
    auto from=SCR_ReadVector3(LuaObject(L,2));
    auto to=SCR_ReadVector3(LuaObject(L,3));
    auto* arc=String(L,4);
    if (!brain.mSim || !brain.mSim->mMap) throw LuaRuntimeError("AI brain has no terrain");
    auto& terrain=brain.mSim->mMap->Heights();
    from.y+=1.f;
    to.y+=.5f;
    bool blocked=false;
    if (!_stricmp(arc,"none")) {
        blocked=Blocked(terrain,from,to,true);
    } else {
        // 0x1541974 stores successive changes in height for the four
        // segments. Each new segment starts at the prior displaced end.
        auto step=(to-from)*.25f;
        float length=float(draw::Sqrt((step.x*step.x+step.z*step.z)+step.y*step.y));
        float scale=!_stricmp(arc,"low") ? .5f:2.f;
        for (float offset:{.707f,.293f,-.293f,-.707f}) {
            auto next=from+step;
            next.y+=(offset*length)*scale;
            if (Blocked(terrain,from,next,false)) { blocked=true;break; }
            from=next;
        }
    }
    lua_pushboolean(L,blocked);
    return 1;
}
} // namespace

const LuaBinding threatQueries[]{
    {"AssignThreatAtPosition","CAiBrain:AssignThreatAtPosition(armyIndex, position, threat, [decay], [threattype])",Method<AssignThreatAtPosition>},
    {"GetThreatAtPosition","CAiBrain:GetThreatAtPosition(position, ring, restriction, [threatType], [armyIndex] )",Method<GetThreatAtPosition>},
    {"GetThreatBetweenPositions","CAiBrain:GetThreatBetweenPositions( position, position, restriction, [threatType], [armyIndex] )",Method<GetThreatBetweenPositions>},
    {"GetHighestThreatPosition","CAiBrain:GetHighestThreatPosition( ring, restriction, [threatType], [armyIndex] )",Method<GetHighestThreatPosition>},
    {"GetThreatsAroundPosition","CAiBrain:GetThreatsAroundPosition( position, ring, restriction, [threatType], [armyIndex] )",Method<GetThreatsAroundPosition>},
    {"CheckBlockingTerrain","CAiBrain:CheckBlockingTerrain( startPos, endPos, arcType )",Method<CheckBlockingTerrain>}
};
} // namespace Moho::ai_lua
