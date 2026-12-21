#include "worldview_native.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/SimResources.h"
#include "worldbuild_fixture.h"
#include <algorithm>

namespace worldselect {
struct Builder : Native {
    using Native::Native;
    void Build(const BuildPlan& e,const std::uint16_t* samples,const unsigned char* water) {
        view.army=0;
        auto flag=std::make_shared<bool>(false);
        orders.refresh=flag;
        orders.onIssued=[](const auto& selected,const SUnitCommand& order,bool clear) {
            Show(0xc01);Show(order.mType);Show(clear);
            for (auto* unit:selected) Show(unit->mId.value);
        };
        HeightMap heights(side,side);
        std::copy_n(samples,(side+1)*(side+1),heights.Data());
        STIMap map(heights);
        map.SetWater(e.water,8);
        map.SetPlayableArea(area);
        CSimResources resources;
        if (e.deposit) resources.Add(RESTYPE_Mass,{21,17,23,19});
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
        bp->mFootprint={2,2,15,0,0,-50,50};
        bp->mPhysics.mSkirtSizeX=bp->mPhysics.mSkirtSizeZ=0;
        bp->mPhysics.mBuildOnLayerCaps=ELayer(e.layers);
        bp->mPhysics.mBuildRestriction=e.mass?RULEUBR_OnMassDeposit:RULEUBR_None;
        bp->mPhysics.mCanIgnoreWaterBuildCap=e.overrideWater;
        units[2].mFlags698=e.flags;
        units[2].mBeingBuilt=e.underway;
        WorldOrderServices s;
        s.map=&map;s.resources=&resources;s.checkPlacement=e.enable;s.waterChecks=e.waterChecks;
        s.queryUnits=[&](const gpg::AxisAlignedBox& box,unsigned flags) {
            Show(flags);Point(&box.low.x);Point(&box.high.x);
            return UserOrderContext::Units{&units[2]};
        };
        SCoordsVec2 point{e.point[0],e.point[2]};
        Show(world.WithinBuildRange(map,*bp,point));
        for (auto* ignore:{static_cast<UserCommand*>(nullptr),commands[2]}) {
            BuildSite site{};
            bool allowed=world.CanBuild(s,*bp,point,site,ignore);
            WorldOrderServices indexed=s;
            indexed.queryUnits={};
            BuildSite result{};
            if (allowed!=world.CanBuild(indexed,*bp,point,result,ignore)) std::abort();
            Show(allowed);
            Point(&site.position.x);Show(site.layers);
        }
        WorldOrderEvent event;
        event.kind=WorldOrderEvent::Build;event.blueprint=bp;
        event.modifiers=e.underway || e.pending;
        event.position={point.x,e.point[1],point.z};
        world.Dispatch(event,s);
        Show(*flag);
    }
};
} // namespace worldselect
int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::dispatchRecords);
    catalog.Publish();
    worldselect::DispatchBuild<worldselect::Builder>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512);
}
