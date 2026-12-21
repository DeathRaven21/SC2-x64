#pragma once
#include "motionterrain_fixture.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"

namespace motionterrain {
using namespace Moho;
struct Native {
    struct Agent : NavigationAgent {
        void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
    } agent;
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    HeightMap heights{dim,dim};
    STIMap map{heights};
    PathGrid cost;
    PathGrids grids;
    Sim sim;
    RUnitBlueprint bp{"ground",&spec};
    Unit unit{&sim},platform{&sim};
    CUnitMotion motion{unit};
    VTransform pose{};
    Native() {
        sim.mMap=&map;
        grids.costs.push_back(&cost);
        sim.mPathGrids=&grids;
        unit.mConstant.mBlueprint=platform.mConstant.mBlueprint=&bp;
        platform.mVariable.mTransform28.position={8,7,8};
    }
    void Begin(const Data& d) {
        std::copy(std::begin(d.heights),std::end(d.heights),heights.Data());
        map.SetWater(d.active,d.water);
        cost={dim,dim,{},d.costs};
        unit.mNavigationAgent=d.agent ? &agent:nullptr;
        agent.mFlagsA8=d.skip;
        unit.mUnitVariable.mMovement=ERuleBPUnitMovementType(d.movement);
        unit.mUnitVariable.mAttributes.mValues[1]=d.offset;
        bp.mSizeX=d.sx;bp.mSizeZ=d.sz;
        bp.mPhysics.mRaisedPlatforms.assign(d.platform,d.platform+12);
        bp.mPhysics.mStandUpright=d.upright;
        bp.mPhysics.mSinkLower=d.sink;
        platform.mVariable.mUnknown115=d.dead;
        motion.mRaisedPlatform.Set(d.linked ? &platform:nullptr);
        motion.mGroundHeight=d.height;
        motion.mGroundNormal=d.normal;
        motion.mRoll=d.first;
        motion.mNormalOffsetD8=d.second;
        motion.mUnknown90=d.request;
        auto q=d.pose.rotation;
        pose={{q.w,q.x,q.y,q.z},d.pose.position};
    }
    void Tick(bool again) {
        if (again) pose.position.x+=.25f;
        motion.ConformToTerrain(pose);
        auto q=pose.rotation;
        Show({{q.w,q.x,q.y,q.z},pose.position},motion.mGroundHeight,motion.mGroundNormal,
             motion.mUnknown90,motion.mRaisedPlatform.Get()!=nullptr);
    }
};
} // namespace motionterrain
