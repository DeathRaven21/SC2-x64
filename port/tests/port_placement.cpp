#include "worldview_native.h"
#include "../src/moho/Camera.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/SimResources.h"
#include "../src/moho/UIBuildDragger.h"
#include "placement_fixture.h"
#include "shape_batch.h"
#include "../src/moho/PlacementOverlay.h"
#include "../src/moho/UserWorldInput.h"
#include <algorithm>

namespace worldselect {
struct Submission : draw::BuildOrderTarget {
    shapes::Session batch;
    PrimitiveBatch& Queue() override { return batch; }
    void Select(const char* name) override { Text(name); }
    void White() override { std::putchar('w'); }
};
struct Preview : Native {
    using Native::Native;
    void Place(const PlacePlan& e,const std::uint16_t* samples,const unsigned char* water) {
        view.army=0;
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
        s.map=&map;s.resources=&resources;s.checkPlacement=e.enable;s.waterChecks=e.waterChecks;
        s.queryUnits=[&](const gpg::AxisAlignedBox&,unsigned) {
            return UserOrderContext::Units{&units[2]};
        };
        draw::Camera camera;
        camera.world.Reset();
        camera.SetViewport({-1,-1},{2,2});
        camera.matrices.viewProjection={};
        camera.matrices.view={};
        camera.matrices.projection={};
        camera.scaled={};
        camera.pixel={0,0,0,.03125f};
        auto& rows=camera.matrices.viewProjection.row;
        rows[0][0]=rows[3][3]=1;
        rows[2][1]=-1;
        UIBuildDragger drag(orders,world,s);
        drag.mCamera=&camera;
        drag.mDisplayWidth=e.displayWidth;
        if (e.subset) drag.mBuilders.try_emplace(&units[1],&units[1]);
        PreviewPlan v(e.index);
        army.mEconomy.mValues[0]={v.available[0],v.available[1],0};
        bp->mEconomy.mEnergyValue=v.price[0];bp->mEconomy.mMassValue=v.price[1];
        for (int j=0;j<2;++j) {
            auto& attr=units[j].mUnitVariable.mAttributes.mValues;
            attr[21]=v.multiplier[j][0];
            attr[22]=v.multiplier[j][1];
        }
        WorldOrderEvent event;
        event.kind=e.kind==3?WorldOrderEvent::Build:WorldOrderEvent::Place;
        event.blueprint=bp;
        float p[3];PreviewPoint(e,p);
        draw::BuildPreview preview(orders,world,s);
        auto ghost=preview.Site(drag,event,{p[0],p[1],p[2]},unsigned(v.number));
        Show(ghost.color);Show(unsigned(ghost.state));Point(&ghost.position.x);
        Submission batch;
        std::vector<UserEntity*> visible;
        if (v.nearby) visible={&units[2],nullptr};
        preview.DrawCursor(batch,camera,event,{ghost},visible,100.f,(e.index&1)!=0);
        ghost=preview.TemplateSite(*bp,{p[0],p[1],p[2]});
        Show(ghost.color);Show(unsigned(ghost.state));Point(&ghost.position.x);
    }
};
} // namespace worldselect
int main(int argc,char** argv) {
    bindtest::Entities host;
    auto data=worldselect::PlaceCatalog();
    bindtest::EntitiesSession catalog(data.c_str());
    catalog.Publish();
    worldselect::PlaceCases<worldselect::Preview>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512);
}
