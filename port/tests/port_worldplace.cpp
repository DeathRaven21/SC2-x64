#include "worldview_native.h"
#include "../src/moho/Camera.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/SimResources.h"
#include "../src/moho/UIBuildDragger.h"
#include "worldplace_fixture.h"
#include "../src/moho/UserWorldInput.h"
#include <algorithm>

namespace worldselect {
struct Gesture : Native {
    using Native::Native;
    void Place(const PlacePlan& e,const std::uint16_t* samples,const unsigned char* water) {
        UIBuildDragger::mSearchRadius=e.SearchRadius();
        UIBuildDragger::mSnapFactor=e.SnapFactor();
        ScriptState state;
        auto* L=state.Get();
        if (state.Run(e.Script().c_str(),"@mode")) std::abort();
        view.army=0;
        view.lua=L;
        auto flag=std::make_shared<bool>(false);
        orders.refresh=flag;
        BuildTemplate placement;
        orders.onIssued=[&](const auto& selected,const SUnitCommand& order,bool clear) {
            if (e.index&2) placement.ClearTemplate();
            Show(0xc01);Show(order.mType);Show(clear);
            for (auto* unit:selected) Show(unit->mId.value);
        };
        HeightMap heights(side,side);
        std::copy_n(samples,(side+1)*(side+1),heights.Data());
        STIMap map(heights);
        map.SetWater(e.water,8);
        map.SetPlayableArea(area);
        CSimResources resources;
        if (e.deposit) for (auto& d:e.deposits)
            resources.Add(EResourceType(d.type),{d.x,d.z,d.x+2,d.z+2});
        army.mUnknown10D=e.allowWater;
        PathGrid surface{side,side,{},water};
        paths.costs.resize(5);
        paths.costs[4]=&surface;
        for (auto& u:units) {
            auto* b=u.mBlueprint->AsUnit();
            b->mFootprint={2,2,15,0,0,-50,50};
            b->mPhysics.mSkirtSizeX=b->mPhysics.mSkirtSizeZ=0;
            b->mEconomy.mMaxBuildDistance=e.limit;
        }
        auto* bp=commands[2]->mConstant.mBlueprint->AsUnit();
        bp->mFootprint={std::uint8_t(e.sizeX),std::uint8_t(e.sizeZ),15,0,0,-50,50};
        bp->mPhysics.mSkirtSizeX=float(e.sizeX);
        bp->mPhysics.mSkirtSizeZ=float(e.sizeZ);
        bp->mPhysics.mBuildOnLayerCaps=ELayer(e.layers);
        bp->mPhysics.mBuildRestriction=decltype(bp->mPhysics.mBuildRestriction)(e.type);
        bp->mPhysics.mCanIgnoreWaterBuildCap=e.overrideWater;
        units[2].mFlags698=e.flags;
        units[2].mBeingBuilt=e.underway;
        WorldOrderServices s;
        s.buildTemplate=&placement;
        s.map=&map;s.resources=&resources;s.checkPlacement=e.enable;s.waterChecks=e.waterChecks;
        s.queryUnits=[&](const gpg::AxisAlignedBox&,unsigned) {
            return UserOrderContext::Units{&units[2]};
        };
        s.controller=e.pad;
        s.sound=Text;
        WorldCursor cursor;
        cursor.position=view.cursor;
        cursor.valid=true;
        struct Widget : CScriptObject {
            gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
            gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
        } widget;
        UserWorldInput input(world,s,widget);
        MauiEvent event;
        event.type=MET_ButtonPress;
        event.modifiers=e.keys;
        bool captured=false;
        input.selection.capturePointer=[&](bool on) {
            if (on==captured) std::abort();
            captured=on;
        };
        draw::Camera camera;
        camera.world.Reset();
        camera.SetViewport({-1,-1},{2,2});
        camera.matrices.viewProjection={};
        auto& rows=camera.matrices.viewProjection.row;
        rows[0][0]=rows[3][3]=1;
        rows[2][1]=-1;
        input.selection.camera=&camera;
        {
            UIBuildDragger probe(orders,world,s);
            probe.mCamera=&camera;
            probe.mDisplayWidth=e.displayWidth;
            if (e.type) {
                BuildSite out{};
                Show(probe.SnapDeposit(*bp,{e.final[0],e.final[1],e.final[2]},out));
                Point(&out.position.x);
            }
            BuildSite out{};
            Show(probe.OffsetSite(*bp,{e.point[0],e.point[2]},int(e.index%5)-2,int(e.index%7)-3,out));
            Point(&out.position.x);
            SOCellPos cell{e.CellX(),e.CellZ()};
            BuildSite direct{},search{};
            Show(world.CanBuildAtCell(s,*bp,cell,direct));
            Point(&direct.position.x);Show(direct.layers);
            Show(probe.FindSiteAtCell(*bp,cell,search));
            if (e.SearchRadius()>0) {
                Point(&search.position.x);
                Show(search.layers);
            } else if (search.position.x!=0 || search.position.y!=0 || search.position.z!=0 || search.layers)
                std::abort();
        }
        auto capture=[&](int key) {
            event.keyCode=key;
            input.BeginBuild(event);
            if (!captured || !input.BuildDrag() || input.BuildDrag()->mKey!=key) std::abort();
            Show(key);
        };
        if (e.index%3==0) capture(11);
        capture(9);
        input.CancelBuild();
        if (input.BuildDrag() || captured) std::abort();
        capture(e.pad?4:1);
        auto& drag=*input.BuildDrag();
        drag.mDisplayWidth=e.displayWidth;
        drag.mAppend=e.append;
        placement.mWidth=e.width;placement.mHeight=e.height;
        for (U i=0;i<e.entries;++i) {
            auto p=e.GetEntry(i);
            placement.Add({{p.offset[0],p.offset[1],p.offset[2]},p.index,p.name});
        }
        if (e.subset) drag.mBuilders.try_emplace(units+1,units+1);
        bool replaced=false;
        drag.mAfterIssue=[&] {
            Show(0x1234);
            // A HUD callback can start a new capture during release. The
            // old gesture must not discard the replacement on return.
            if (e.pad && (e.index&1)) {
                MauiEvent next;
                next.keyCode=96;
                input.BeginBuild(next);
                replaced=true;
            }
        };
        Point(&drag.mStart.x);Point(&drag.mEnd.x);
        cursor.position={e.final[0],e.final[1],e.final[2]};
        event.type=MET_MouseMotion;
        if (!input.Handle(event,cursor)) std::abort();
        Point(&drag.mEnd.x);
        if (!e.pad) {
            drag.End(cursor,e.keys);
            Point(&drag.mStart.x);Point(&drag.mEnd.x);
            Show(U(drag.mBuilders.size()));
            input.CancelBuild();
        } else {
            event.type=MET_JoystickButtonRelease;
            if (!input.Handle(event,cursor)) std::abort();
        }
        if (replaced) {
            if (!captured || !input.BuildDrag() || input.BuildDrag()->mKey!=96) std::abort();
            input.BeginSelection(event,cursor);
            if (!captured || input.BuildDrag() || !input.SelectionDrag()) std::abort();
            input.CancelSelection();
        }
        if (captured || input.BuildDrag()) std::abort();
        Show(*flag);
        for (auto& u:units) Show(U(u.mQueue->Commands().size()));
        lua_getglobal(L,"result");
        Text(lua_tostring(L,-1));
        lua_pop(L,1);
        view.lua=nullptr;
    }
};
} // namespace worldselect
int main(int argc,char** argv) {
    bindtest::Entities host;
    auto data=worldselect::PlaceCatalog();
    bindtest::EntitiesSession catalog(data.c_str());
    catalog.Publish();
    worldselect::PlaceCases<worldselect::Gesture>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512);
}
