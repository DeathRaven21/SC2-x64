#include "worldview_native.h"
#include "../src/moho/UICommandGraph.h"
#include "../src/moho/Camera.h"
#include "worldgraph_fixture.h"

namespace worldselect {
struct HitDriver : Native {
    using Native::Native;
    void Hit(const HitPlan& p) {
        ScriptState ui;
        auto* L=view.lua=ui.Get();
        if (ui.Run(waypointScript,"@waypoint")) std::abort();
        WorldOrderServices services;
        {
            UICommandGraph graph(orders,world,services);
            auto params=[&] {
                graph.ReadWaypointParams();
                auto& v=graph.Params();
                auto number=[](float x) {
                    U bits;
                    std::memcpy(&bits,&x,4);
                    Show(bits);
                };
                Show(v.curveSegments);
                number(v.curveSmoothness);number(v.pathSmoothness);number(v.maxTextLOD);
                Show(v.maxNodeUnits);
                number(v.minSize);number(v.maxSize);number(v.lineScale);number(v.clickScale);
            };
            params();
            graph.Show(true);
            if (ui.Run(updateScript,"@update")) std::abort();
            params();
            if (ui.Run(clearScript,"@clear")) std::abort();
            params();
            draw::Camera camera;
            camera.world.Reset();
            camera.world.planes.resize(p.clips,{});
            for (U j=0;j<p.clips;++j) {
                auto* c=p.clip[j];
                camera.world.planes[j]={{c[0],c[1],c[2]},c[3]};
            }
            std::memcpy(camera.matrices.viewProjection.row,p.matrix,64);
            camera.pixel={p.pixel[0],p.pixel[1],p.pixel[2],p.pixel[3]};
            camera.origin={p.viewport[0],p.viewport[1]};
            camera.size={p.viewport[2],p.viewport[3]};
            auto pick=[&](float x,float y) { return graph.Pick(camera,{x,y}); };
            Show(pick(0,0));
            for (auto* cmd:commands) graph.Track(*cmd);
            U j=0;
            for (const auto& entry:graph.Waypoints()) {
                auto* cmd=entry.first;
                auto& node=*graph.Find(*cmd);
                node.id=j+42;
                float data[4];
                p.Data(j,data);
                node.position={data[0],data[1],data[2]};
                node.weight=data[3];
                node.size=p.Size(j);
                auto center=node.Position();
                Point(&center.x);
                cmd->AddUnit(3,units[j==1 && p.selected?0:2]);
                ++j;
            }
            p.Query(pick);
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
    bindtest::EntitiesSession catalog(worldselect::dispatchRecords);
    catalog.Publish();
    worldselect::HitCases<worldselect::HitDriver>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512);
}
