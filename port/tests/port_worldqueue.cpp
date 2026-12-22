#include "worldview_native.h"
#include "../src/moho/CommandStyles.h"
#include "../src/moho/SpatialTree.h"
#include "worldqueue_fixture.h"

namespace worldselect {
struct QueueDriver : Native {
    using Native::Native;
    void Populate(const QueuePlan& p) {
        ScriptState ui;
        auto* L=view.lua=ui.Get();
        if (ui.Run(queueScript,"@queue")) std::abort();
        SpatialTree scene;
        scene.Resize(side,side);
        SpatialTreeEntry entries[3];
        for (U i=0;i<3;++i) {
            auto point=units[i].mPosition;
            entries[i].Attach(scene,units+i,0x100,{{point.x,0,point.z},{point.x+1,3,point.z+1}});
            if (p.skip[i]) units[i].mUnitVariable.mUnknown20=std::uint64_t(1)<<37;
        }
        for (U j=0;j<5;++j) {
            auto* bp=static_cast<RUnitBlueprint*>(orders.rules->AtOrdinal(j));
            bp->mAir.mCanFly=p.Air(j);
            bp->mAir.mMaxAirspeed=p.AirSpeed(j);
            bp->mPhysics.mMaxSpeed=p.Speed(j);
        }
        for (U j=0;j<4;++j) commands[j]->AddUnit(3,units[p.Member(j)]);
        if (p.n%3) commands[1]->AddUnit(3,units[(p.Member(1)+1)%3]);
        if (p.EntityTarget()) {
            UserCommandTarget target;
            target.type=STITARGET_Entity;
            target.entity.Set(units+1);
            commands[1]->SetTarget(4,target);
        }
        WorldOrderServices services;
        {
            UICommandGraph graph(orders,world,services);
            graph.scene=&scene;
            auto sheet=std::shared_ptr<ID3DTextureSheet>(reinterpret_cast<ID3DTextureSheet*>(1),[](auto*){});
            graph.LoadStyles({[&](const char* name) {
                if (std::strcmp(name,"shared.dds")) std::abort();
                return sheet;
            },{}});
            lua_getglobal(L,"params");
            lua_pushinteger(L,p.Limit());
            lua_setfield(L,-2,"ui_CommandGraphMaxNodeUnits");
            lua_pop(L,1);
            graph.ReadWaypointParams();
            graph.Show(true);
            for (U phase=0;phase<2;++phase) {
                orders.cursorTarget.Set(!phase && p.target<3?units+p.target:nullptr);
                graph.Collect(phase?~0u:p.hover);
                graph.Layout();
                Show(graph.Lines().size());
                for (auto& group:graph.Lines()) {
                    if (group.first!=sheet) std::abort();
                    Show(group.second.size());
                    for (auto* edge:group.second) { Show(edge->source->id);Show(edge->dest->id); }
                }
                for (U i=0;i<8;++i) {
                    auto& cmd=*commands[i%4];
                    auto* node=i<4?graph.FindOrigin(cmd):graph.Find(cmd);
                    Show(node!=nullptr);
                    if (!node) continue;
                    auto number=[](float x) {
                        U bits;
                        std::memcpy(&bits,&x,4);
                        Show(bits);
                    };
                    Show(node->id);
                    Point(&node->position.x);number(node->weight);
                    Show(node->terminal);
                    Point(&node->source.x);
                    Point(&node->tangent.x);number(node->size);
                    Show(node->incoming.size());Show(node->outgoing.size());
                    Show(node->incoming.capacity());Show(node->outgoing.capacity());
                    Show(node->incoming.mStart==node->incoming.mOriginal);
                    Show(node->outgoing.mStart==node->outgoing.mOriginal);
                    Show(bool(node->ghost));
                    for (auto* edge:node->outgoing) {
                        if (edge->source!=node) std::abort();
                        Show(edge->dest->id);Show(edge->count);number(edge->width);
                        Show(edge->highlighted);
                        number(edge->output);number(edge->input);
                        Show(edge->TravelTicks(orders.entities));
                    }
                }
            }
        }
        if (lua_gettop(L)) std::abort();
        lua_getglobal(L,"result");
        Text(lua_tostring(L,-1));
        lua_pop(L,1);
        view.lua=nullptr;
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::queueRecords);
    catalog.Publish();
    worldselect::QueueCases<worldselect::QueueDriver>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512);
}
