#include "worldview_native.h"
#include "../src/moho/UICommandGraph.h"
#include "commandtime_fixture.h"

namespace worldselect {
struct TimeDriver : Native {
    using Native::Native;
    void Compare(const TimePlan& p,ScriptState& ui) {
        auto* L=view.lua=ui.Get();
        auto init="result='' mode="+std::to_string(p.Mode());
        if (ui.Run(init.c_str(),"@time")) std::abort();
        const char* names[]{"u0","u1","u2"};
        for (U j=0;j<3;++j) {
            int top=lua_gettop(L);
            lua_getglobal(L,names[j]);
            if (!units[j].Attach(LuaObject(L,-1))) std::abort();
            lua_settop(L,top); // first script holder can leave the metatable miss on the stack
            units[j].mUnitVariable.mUnknownD4[0]={p.Project(j)};
            units[j].mHealth=p.Health(j);
            units[j].mMaxHealth=p.MaxHealth(j);
        }
        CommandWaypoint nodes[5];
        CommandEdge edges[8];
        U used=0;
        for (U i=0;i<5;++i) {
            auto& node=nodes[i];
            if (i<4) {
                auto* bp=commands[i]->mConstant.mBlueprint->AsUnit();
                bp->mPhysics.mMaxSpeed=p.Speed(i);
                if (!p.Blueprint(i)) commands[i]->mConstant.mBlueprint=nullptr;
                for (U j=0;j<3;++j) if (p.Member(i,j)) commands[i]->AddUnit(3,units[j]);
                node.command.Set(commands[i]);
                auto* pos=p.plan.target[i];
                node.position={pos[0],pos[1],pos[2]};
            }
            node.weight=1;
            node.arrival=p.Cached(i);
            Show(node.BuildTicks(orders));
        }
        p.Connections([&](U a,U b) {
            auto* edge=edges+used++;
            edge->source=a<5?nodes+a:nullptr;
            edge->dest=nodes+b;
            auto& list=nodes[b].incoming;
            list.InsertRange(list.end(),&edge,&edge+1);
        });
        for (U root:{3u,2u,1u,0u,3u}) {
            nodes[root].Estimate(orders,p.tick);
            for (auto& node:nodes) Show(node.arrival);
        }
        if (lua_gettop(L)) std::abort();
        lua_getglobal(L,"result");
        Text(lua_tostring(L,-1));
        lua_pop(L,1);

        if (p.n==0) {
            // Failure of builder B should leave A's contribution and restore
            // the stack. The original resumes via a compiler SEH frame.
            if (ui.Run("result='' mode=8","@failed") || nodes[0].BuildTicks(orders)!=51 ||
                lua_gettop(L)!=0) std::abort();
            lua_getglobal(L,"result");
            if (std::strcmp(lua_tostring(L,-1),"IA0B0")) std::abort();
            lua_pop(L,1);
            CommandWaypoint loop;
            CommandEdge edge;
            edge.source=edge.dest=&loop;
            auto* pointer=&edge;
            loop.incoming.InsertRange(loop.incoming.end(),&pointer,&pointer+1);
            loop.Estimate(orders,0);
            if (loop.arrival!=~0u) std::abort();
        }
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::timingRecords);
    catalog.Publish();
    Moho::ScriptState ui;
    if (ui.Run(worldselect::timingScript,"@time")) std::abort();
    worldselect::TimeCases<worldselect::TimeDriver>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512,ui);
}
