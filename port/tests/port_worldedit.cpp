#include "worldview_native.h"
#include "../src/moho/UICommandDragger.h"
#include "../src/moho/UserWorldInput.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/SimResources.h"
#include "../src/moho/SpatialTree.h"
#include "worldedit_fixture.h"
#include <algorithm>

namespace worldselect {
struct EditDriver : Native {
    using Native::Native;
    void Edit(const EditPlan& e,const std::uint16_t* samples) {
        ScriptState ui;
        auto* L=ui.Get();
        if (ui.Run(dragScript,"@commandgraph")) std::abort();
        view.army=0;
        view.lua=L;
        HeightMap heights(side,side);
        std::copy_n(samples,(side+1)*(side+1),heights.Data());
        STIMap map(heights);
        map.SetPlayableArea(area);
        CSimResources resources;
        SpatialTree scene;
        scene.Resize(side,side);
        SpatialTreeEntry entries[3];
        for (U i=0;i<3;++i) {
            auto p=units[i].mPosition;
            entries[i].Attach(scene,units+i,0x100,{{p.x,0,p.z},{p.x+1,3,p.z+1}});
        }
        auto& cmd=*commands[2];
        auto* bp=cmd.mConstant.mBlueprint->AsUnit();
        bp->mFootprint={2,2,15,0,0,-50,50};
        bp->mPhysics.mSkirtSizeX=bp->mPhysics.mSkirtSizeZ=0;
        bp->mPhysics.mBuildOnLayerCaps=ELayer(1);
        bp->mPhysics.mBuildRestriction=RULEUBR_None;
        cmd.AddUnit(3,units[0]);
        if (e.entity) {
            UserCommandTarget target;
            target.type=STITARGET_Entity;
            target.entity.Set(units+2);
            cmd.SetTarget(4,target);
        }
        WorldOrderServices s;
        s.map=&map;s.resources=&resources;s.checkPlacement=e.enable;
        s.queryUnits=[&](const gpg::AxisAlignedBox& box,unsigned layer) {
            gpg::fastvector_n<void*,100> hits;
            scene.Query(layer,box,hits);
            UserOrderContext::Units out;
            for (auto* hit:hits) out.push_back(static_cast<UserUnit*>(hit));
            return out;
        };
        struct Widget : CScriptObject {
            gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
            gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
        } widget;
        s.controller=e.pad;
        UserWorldInput input(world,s,widget);
        bool captured=false;
        input.selection.capturePointer=[&](bool on) {
            if (on==captured) std::abort();
            captured=on;
        };
        // The edit fixture starts with an empty graph and adds just the
        // captured command. The scene is used when the drag retargets it.
        auto& graph=input.CommandGraph();
        auto* node=e.tracked?&graph.Track(cmd):nullptr;
        input.selection.scene=&scene;
        auto sample=[&] {
            if (!node) return;
            Point(&node->position.x);
            U bits{};
            std::memcpy(&bits,&node->weight,4);
            Show(bits);Show(unsigned(node->dragging)|(unsigned(node->valid)<<16));
        };
        MauiEvent event;
        event.type=MET_ButtonPress;
        event.keyCode=1;
        event.x=50;event.y=100;
        event.button=e.pad?EMJB_A:EMJB_None;
        event.modifiers=e.n&15;
        WorldCursor cursor;
        cursor.valid=true;
        cursor.position={e.point[0],e.point[1],e.point[2]};
        cursor.hoveredCommand=e.id;
        if (e.pad) input.BeginEdit(event,e.id);
        else if (!input.Handle(event,cursor)) std::abort();
        auto* drag=input.EditDrag();
        if (!captured || !drag || drag->Key()!=event.keyCode) std::abort();
        drag->onPadRelease=[] { Show(0xbad); };
        sample();
        for (U i=0;i<e.motions;++i) {
            event.type=MET_MouseMotion;
            if (!input.Handle(event,cursor)) std::abort();
            sample();
        }
        cursor.position={e.end[0],e.end[1],e.end[2]};
        if (e.abort) input.CancelEdit();
        else {
            event.type=e.pad?MET_JoystickButtonRelease:MET_ButtonRelease;
            if (!input.Handle(event,cursor)) std::abort();
        }
        if (input.EditDrag() || captured || lua_gettop(L)) std::abort();
        sample();
        auto out=cmd.Target(orders.entities).ToSimulation();
        Show(out.mType);Show(out.mEntity.value);
        if (out.mType==STITARGET_Position) Point(&out.mPosition.x);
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
    worldselect::EditCases<worldselect::EditDriver>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512);
}
