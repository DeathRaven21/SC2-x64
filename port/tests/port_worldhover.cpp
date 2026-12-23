#include "worldview_native.h"
#include "../src/moho/BuildTemplate.h"
#include "../src/moho/UICommandGraph.h"
#include "../src/moho/UserWorldInput.h"
#include "../src/moho/UserWorldCursor.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/SimResources.h"
#include "worldhover_fixture.h"
#include "../src/moho/WorldViewSettings.h"
#include <algorithm>

namespace worldselect {
struct HoverDriver : Native {
    using Native::Native;
    void Hover(const HoverPlan& p) {
        ScriptState ui;
        auto* L=view.lua=ui.Get();
        if (ui.Run(hoverScript,"@hover") || ui.Run(p.CommandMode(),"@mode")) std::abort();
        view.army=0;
        draw::Camera cam;
        cam.SetViewport({0,0},{800,600});
        cam.SetOrthographic(80,60,1,256);
        cam.SetLookAt({13.5f,60,15},{13.5f,0,15},{0,0,-1});
        struct Widget : CScriptObject {
            gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
            gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
        } widget;
        // Match the original driver's placement vector.
        BuildTemplate placement;
        if (p.buildTemplate) placement.Add({{},0,"factory"});
        WorldOrderServices services;
        services.buildTemplate=&placement;
        HeightMap heights(side,side);
        std::fill_n(heights.Data(),(side+1)*(side+1),std::uint16_t(256));
        STIMap map(heights);
        map.SetPlayableArea(area);
        CSimResources resources;
        resources.Add(EResourceType(p.deposit),{13,14,15,16});
        services.map=&map;
        services.resources=&resources;
        auto* bp=commands[2]->mConstant.mBlueprint->AsUnit();
        bp->mFootprint={2,2,15,0,0,0,0};
        bp->mPhysics.mBuildRestriction=decltype(bp->mPhysics.mBuildRestriction)(p.restriction);
        services.controller=p.pad;
        UserWorldInput input(world,services,widget);
        input.selection.camera=&cam;
        auto& node=input.CommandGraph().Track(*commands[2]);
        node.position=units[1].mPosition;node.weight=1;
        auto* hovered=units[1].mBlueprint->AsUnit();
        hovered->mFootprint={2,5,15,0,0,0,0};
        hovered->mPhysics.mMotionType=ERuleBPUnitMovementType(p.motion);
        hovered->mAir.mCanFly=p.motion==2;
        auto entity=[](UserEntity* e) { return e?e->mId.value:~0u; };
        auto number=[](float v) {
            U bits;
            std::memcpy(&bits,&v,4);
            Show(bits);
        };
        WorldCursorState state;
        state.focused=p.active;
        state.padFocus=p.padFocus;
        state.allowTargets=p.targets;
        state.allowCommands=p.graph;
        state.blocked=p.blocked;
        using S=WorldViewSettings;
        S::magnetismEnable=p.padSnap;
        S::magnetismInRange=p.Range();
        S::magnetismMobileRangeMod=p.MobileRange();
        S::magnetismAirRangeMod=p.AirRange();
        S::extractSnapTolerance=p.Tolerance();
        S::minExtractSnapPixels=p.MinPixels();
        S::maxExtractSnapPixels=p.MaxPixels();
        state.current.position=view.cursor;
        state.current.valid=true;
        state.terrain=[&](draw::Point2) { return gpg::Vector3{p.point[0],p.point[1],p.point[2]}; };
        state.padTarget=[&](UserEntity* e) { Show(entity(e));return p.accept; };
        state.display=[](const WorldCursor& hit) { Show(0xfed);Show(hit.valid); };
        for (U phase=0;phase<2;++phase) {
            state.pick=[&](draw::Point2 pt,float radius) {
                number(pt.x);number(pt.y);number(radius);
                if (radius==4) return p.Hit(phase)?units:nullptr;
                return p.Near(phase)?units+1:nullptr;
            };
            input.UpdateCursor(state,{p.screen[0],p.screen[1]});
            auto& hit=state.current;
            Show(hit.valid);Point(&hit.position.x);
            Show(entity(hit.target.Get()));Show(hit.hoveredCommand);number(hit.feedback.x);number(hit.feedback.y);
            if (view.pointerX!=hit.feedback.x || view.pointerY!=hit.feedback.y) std::abort();
            Show(entity(state.nearTarget.Get()));Show(entity(state.locked.Get()));
            Show(state.onTarget);
        }
        if (lua_gettop(L)) std::abort();
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::dispatchRecords);
    catalog.Publish();
    worldselect::HoverCases<worldselect::HoverDriver>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512);
}
