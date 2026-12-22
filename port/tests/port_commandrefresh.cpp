#include "worldview_native.h"
#include "../src/moho/CommandStyles.h"
#include "../src/moho/SpatialTree.h"
#include "commandrefresh_fixture.h"

namespace worldselect {
struct UpdateDriver : Native {
    using Native::Native;
    void Populate(const UpdatePlan& p) {
        ScriptState ui;
        auto* L=view.lua=ui.Get();
        if (ui.Run(updateGraphScript,"@queue")) std::abort();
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
            graph.Initialize({},p.tick,p.hover);
            CommandWaypoint* nodes[4]{};
            auto locate=[&] {
                for (U i=0;i<4;++i) nodes[i]=graph.Find(*commands[i]);
            };
            locate();
            auto check=[&] {
                Show(graph.Dirty());
                Show(graph.Lines().size());
                for (U i=0;i<4;++i) {
                    auto* node=nodes[i];
                    Show(node!=nullptr);
                    if (!node) continue;
                    U id=~0u;
                    for (U j=0;j<4;++j) if (node->command.Get()==commands[j]) id=j;
                    Show(node->id);Show(id);
                    Point(&node->position.x);
                    U bits;
                    std::memcpy(&bits,&node->weight,4);
                    Show(bits);Show(node->dragging);Show(node->arrival);
                    Show(node->incoming.size());Show(node->outgoing.size());
                }
            };
            check();
            auto* drag=nodes[p.Drag()];
            if (drag) drag->dragging=true;
            UserCommandTarget target;
            target.type=STITARGET_Position;
            target.position={p.point[0],p.point[1],p.point[2]};
            commands[p.Edited()]->SetTarget(5,target);
            graph.Update(p.tick+9,p.hover);
            check();
            if (drag) drag->dragging=false;
            units[0].mUnitVariable.mUnknown20^=std::uint64_t(1)<<37;
            graph.Invalidate();
            Show(graph.Dirty());
            graph.Update(p.tick+9,p.hover);
            locate();
            check();
            for (U phase=0;phase<3;++phase) {
                for (U i=0;i<4;++i) if (auto* node=nodes[i])
                    node->id=phase==1?~0u:42+(i+phase+1)%4;
                graph.Update(p.tick+9,p.hover);
                check();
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
    worldselect::UpdateCases<worldselect::UpdateDriver>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512);
}
