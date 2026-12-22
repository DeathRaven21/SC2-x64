#include "UICommandGraph.h"
#include "D3DFont.h"
#include "Camera.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include <algorithm>
#include <limits>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
struct Stack {
    lua_State* L;
    int top=lua_gettop(L);
    ~Stack() { lua_settop(L,top); }
};

bool PushField(lua_State* L,const char* path,const char* key) {
    auto imported=LuaImport(L,path);
    if (!imported.Push() || !lua_istable(L,-1)) return false;
    LuaObject module(L,-1);
    lua_pop(L,1);
    return LuaRawField(module,key).Push();
}

// 0xa2f7e0. The command and selection both refer to the same user objects.
bool Intersects(const UserSelection& selected,const UserSelection& members) {
    for (auto& entry:selected) {
        auto found=members.find(entry.first);
        if (found!=members.end() && found->second.Get()) return true;
    }
    return false;
}
} // namespace

bool CommandWaypoint::Selected(UserOrderContext& orders) const {
    auto* current=command.Get();
    return current && Intersects(orders.Selected(),current->Members(orders.entities));
}

UICommandGraph::~UICommandGraph() {
    if (mVisible) Show(false);
}

void UICommandGraph::Show(bool visible) {
    mVisible=visible;
    auto* L=mOrders.view.lua;
    if (!L) return;
    Stack stack{L};
    if (!PushField(L,"/lua/ui/game/commandgraph.lua","OnCommandGraphShow")) return;
    lua_pushboolean(L,visible);
    lua_pcall(L,1,0,0);                                                        // 0xa2f2e0
}

float UICommandGraph::LineWidth(int count) {
    auto [it,inserted]=mWidths.try_emplace(count,0.f);
    auto* L=mOrders.view.lua;
    if (inserted && L) {
        Stack stack{L};
        if (PushField(L,"/lua/ui/game/commandwaypoint.lua","CalculateWaypointLineWidth")) {
            lua_pushnumber(L,float(count));
            if (!lua_pcall(L,1,1,0)) it->second=float(lua_tonumber(L,-1));     // 0xa2f380
        }
    }
    return it->second;
}

void UICommandGraph::ReadWaypointParams() {
    auto* L=mOrders.view.lua;
    if (!L) return;
    Stack stack{L};
    if (!PushField(L,"/lua/ui/game/commandwaypoint.lua","CommandWaypointParams") ||
        !lua_istable(L,-1)) return;
    LuaObject table(L,-1);
    auto read=[&](const char* key,auto& dst) {
        auto value=LuaRawField(table,key);
        if (!value.Push()) return;
        if (!lua_isnil(L,-1)) dst=lua_tonumber(L,-1);
        lua_pop(L,1);
    };
    read("ui_CurveSegments",mParams.curveSegments);
    read("ui_CurveSmoothness",mParams.curveSmoothness);
    read("ui_PathSmoothness",mParams.pathSmoothness);
    read("ui_CommandGraphMaxNodeUnits",mParams.maxNodeUnits);
    read("ui_MinWaypointSize",mParams.minSize);
    read("ui_MaxWaypointSize",mParams.maxSize);
    read("ui_WaypointLineScale",mParams.lineScale);
    // 0xa24aef writes the same line-scale slot as the previous key.
    read("ui_CommandClickScale",mParams.lineScale);
}

unsigned UICommandGraph::Pick(const draw::Camera& camera,draw::Point2 cursor) const {
    float best=std::numeric_limits<float>::infinity();
    unsigned id=~0u;
    auto selected=mOrders.Selected();
    for (auto& entry:mWaypoints) {
        auto& node=entry.second;
        auto p=node.Position();
        bool clipped=false;
        for (auto& plane:camera.world.planes) {
            auto n=plane.normal;
            if ((n.y*p.y+n.z*p.z)+n.x*p.x-plane.distance>0.f) {
                clipped=true;
                break;
            }
        }
        if (clipped) continue;
        auto d=camera.Project(p)-cursor;
        auto a=camera.pixel;
        float scale=((a.y*p.y+a.z*p.z)+a.x*p.x)+a.w;
        float size=std::max(mParams.minSize,std::min(mParams.maxSize,node.size/scale));
        float distance=float(draw::Sqrt(d.y*d.y+d.x*d.x))*scale;
        auto* command=node.command.Get();
        if (command && command->Type()==UNITCOMMAND_Ferry) distance-=.1f;
        if (!(distance<=mParams.clickScale*(size*scale))) continue;
        if (best>distance || (command && Intersects(selected,command->Members(mOrders.entities)))) {
            id=node.id;
            best=distance;
        }
    }
    return id;
}
} // namespace Moho
