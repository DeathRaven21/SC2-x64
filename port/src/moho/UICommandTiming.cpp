#include "UICommandGraph.h"
#include "LuaCallObserver.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "UnitBlueprint.h"
#include <algorithm>
#include <cstdint>
#include <vector>

namespace Moho {
namespace {
// 0xa23a10. This ID belongs to the builder. Its current project need
// not be the target of the order being drawn.
UserEntity* Project(const UserUnit& unit,const UserEntityMap& entities) {
    auto it=entities.find(unit.mUnitVariable.mUnknownD4[0].value);
    return it==entities.end()?nullptr:it->second;
}

// 0xa2f470. Lua returns seconds per builder. Only the first result counts.
float ConstructSeconds(const LuaObject& model,const UserUnit& unit,const LuaObject& economy) {
    auto* L=model.State();
    if (!L || !model.Push()) return 0;
    int top=lua_gettop(L)-1;
    if (unit.Table().State()!=L || !unit.Table().Push()) lua_pushnil(L);
    if (!economy.Push()) lua_pushnil(L);
    bool failed=LuaCallback(L,2,1,"GetConstructEconomyModel")!=0;
    float seconds=failed?0.f:float(lua_tonumber(L,-1));
    lua_settop(L,top);
    return seconds;
}
} // namespace

unsigned CommandWaypoint::BuildTicks(UserOrderContext& orders) const {
    auto* cmd=command.Get();
    if (!cmd) return 0;
    // The original also resolves the predicted target before reading the
    // constant blueprint. The construction project is resolved per member.
    (void)cmd->Target(orders.entities).Entity();
    auto* bp=cmd->mConstant.mBlueprint;
    auto type=cmd->Type();
    if (type!=UNITCOMMAND_BuildMobile && type!=UNITCOMMAND_BuildFactory) return 0;
    auto* L=orders.view.lua;
    if (!L) return 0;
    auto imported=LuaImport(L,"/lua/sim/game.lua");
    if (!imported.Push()) return 0;
    LuaObject module(L,-1);
    lua_pop(L,1);
    auto model=LuaRawField(module,"GetConstructEconomyModel");
    float remaining=1,rate=0;
    for (auto& entry:cmd->Members(orders.entities)) {
        auto* unit=dynamic_cast<UserUnit*>(entry.second.Get());
        if (!unit || !bp || !(unit->HasCategory(orders.rules,"ENGINEER") ||
                               unit->HasCategory(orders.rules,"FACTORY"))) continue;
        auto* project=Project(*unit,orders.entities);
        if (project && unit->mQueue && unit->mQueue->First()==cmd && project->mMaxHealth>0.f)
            remaining=std::min(remaining,1.f-project->mHealth/project->mMaxHealth);
        try {
            auto economy=LuaRawField(bp->GetLuaObject(L),"Economy");
            float seconds=ConstructSeconds(model,*unit,economy);
            if (seconds>0.f) rate=1.f/seconds+rate;
        } catch (const LuaRuntimeError&) {
            // 0xa26c38 resumes the member loop if this builder has no model.
        }
    }
    if (!(rate>0.f)) return 0;
    // x87 truncates to signed 64 bits and the caller uses only the low 32 bits.
    double ticks=double(remaining)*10./rate;
    if (!(ticks>=-0x1p63 && ticks<0x1p63)) return 0;
    return unsigned(static_cast<std::int64_t>(ticks));
}

void CommandWaypoint::Estimate(UserOrderContext& orders,unsigned tick) {
    if (arrival) return;
    // Stamp before visiting predecessors so patrol loops meet a known time.
    // An explicit stack also handles very long queues without native recursion.
    struct Visit {
        CommandWaypoint* node;
        unsigned latest;
        std::size_t next=0;
    };
    std::vector<Visit> visits{{this,tick}};
    arrival=tick;
    while (!visits.empty()) {
        auto& current=visits.back();
        auto& node=*current.node;
        if (current.next<node.incoming.size()) {
            auto* source=node.incoming[current.next]->source;
            if (!source) {
                ++current.next;
                continue;
            }
            if (!source->arrival && (tick || std::none_of(visits.begin(),visits.end(),
                    [source](const Visit& frame){ return frame.node==source; }))) {
                source->arrival=tick;
                visits.push_back({source,tick});
                continue;
            }
        } else {
            unsigned finish=current.latest+node.BuildTicks(orders);
            node.arrival=node.arrival<finish ? finish:node.arrival-1;
            visits.pop_back();
            if (visits.empty()) break;
        }
        auto& parent=visits.back();
        auto* edge=parent.node->incoming[parent.next++];
        auto travel=edge->TravelTicks(orders.entities);
        parent.latest=std::max(parent.latest,edge->source->arrival+travel);
    }
}
} // namespace Moho
