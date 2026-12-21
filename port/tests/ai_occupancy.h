#pragma once
#include "buildcheck_fixture.h"
#include "build_occupancy.h"
#include "../src/moho/CommandLine.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/SimResources.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"

namespace buildcheck {
using namespace Moho;

struct World {
    occupancy::Spatial terrain;
    SpatialDB grid{dim,dim};
    BuildOccupancy view{terrain.map,terrain.ground,terrain.water,&grid};
    CSimResources resources;
    PathGrid land,water;
    PathGrids paths;
    const char* argv[2]{"fixture","/NoMaSs"};
    CommandLine args{2,argv};
    World() {
        resources.Add(RESTYPE_Mass,{5,5,7,7});
        resources.Add(RESTYPE_Hydrocarbon,{9,8,11,10});
        paths.costs.resize(6);
        paths.costs[1]=&land;
        paths.costs[4]=&water;
    }
    void Begin(Sim& sim,RUnitBlueprint& bp,const Board& b) {
        sim.mOccupancy=&view;
        sim.mResources=&resources;
        sim.mMap=&terrain.map;
        sim.mPathGrids=&paths;
        sim.mWaterChecks=b.waterChecks;
        SOCellPos origin{b.origin.x,b.origin.z};
        land={dim,dim,origin,b.costs[0]};
        water={dim,dim,origin,b.costs[1]};
        terrain.Begin(b);
        terrain.Clear();
        view.dirty=false;
        terrain.Fill(b.mask,b.area,b.fill);
        bp.mFootprint=terrain.main;
        auto& p=bp.mPhysics;
        p.mMaxGroundVariation=b.variation;
        p.mSkirtOffsetX=b.skirt[0]; p.mSkirtOffsetZ=b.skirt[1];
        p.mSkirtSizeX=b.skirt[2]; p.mSkirtSizeZ=b.skirt[3];
        p.mBuildOnLayerCaps=ELayer(b.layers);
        p.mBuildRestriction=ERuleBPUnitBuildRestriction(b.restriction);
        p.mMotionType=ERuleBPUnitMovementType(b.mobile);
    }
    void Add(Unit& unit,RUnitBlueprint& bp,U flags=0x100) {
        unit.mConstant.mBlueprint=&bp;
        unit.mSpatial=std::make_unique<EntitySpatialState>();
        unit.mSpatial->entry=std::make_unique<SpatialEntry>(grid,flags,&unit);
    }
    void Update(Unit& unit,Vector3 pos) {
        unit.mVariable.mTransform28.position=pos;
        auto box=Bounds(pos);
        unit.mSpatial->bounds=box;
        unit.mSpatial->entry->Update(box);
    }
};
} // namespace buildcheck
