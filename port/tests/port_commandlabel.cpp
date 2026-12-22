#include "worldview_native.h"
#include "commandlabel_fixture.h"
#include "../src/moho/CommandGraphDraw.h"
#include "../src/moho/Camera.h"

namespace worldselect {
struct HitDriver : Native {
    using Native::Native;
    void Hit(const HitPlan& p) {
        LabelPlan a(p.n);
        ScriptState ui;
        if (ui.Run(labelScript,"@label") || ui.Run(a.enabled?"enabled=true":"enabled=false","@mode"))
            std::abort();
        CommandStyles styles;
        std::memcpy(styles[p.plan.types[0]].scale.data(),a.size,12);
        CommandWaypoint node;
        std::memcpy(&node.position,a.position[1],12);
        node.weight=a.position[1][3];
        node.size=a.extent;
        node.arrival=a.when;
        if (a.live) node.command.Set(commands[0]);
        commands[0]->AddUnit(3,units[a.member]);
        if (a.cursor<3) orders.cursorTarget.Set(units+a.cursor);
        CommandWaypointParams params;
        params.maxTextLOD=a.limit;
        CommandGraphDraw graph{orders,params,styles,a.hover,a.tick,a.fraction};
        draw::Camera camera;
        std::memcpy(camera.matrices.viewProjection.row,p.matrix,64);
        camera.scaled={p.pixel[0],p.pixel[1],p.pixel[2],p.pixel[3]};
        camera.origin={p.viewport[0],p.viewport[1]};
        camera.size={p.viewport[2],p.viewport[3]};
        auto* L=ui.Get();
        auto label=graph.Label(camera,node,a.now,a.descent,L);
        if (!label.text.empty()) {
            Text(label.text.c_str());
            Show(floats::Bits(label.x));
            Show(floats::Bits(label.y));
        }
        if (lua_gettop(L)) std::abort();
        lua_getglobal(L,"result");
        Text(lua_tostring(L,-1));
        lua_pop(L,1);
    }
};
} // namespace worldselect
int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::dispatchRecords);
    catalog.Publish();
    worldselect::HitCases<worldselect::HitDriver>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512);
}
