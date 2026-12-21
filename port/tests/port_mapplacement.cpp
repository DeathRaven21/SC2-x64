#include "../src/moho/STIMap.h"
#include "../src/moho/CommandLine.h"
#include "../src/moho/Frustum.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/SimResources.h"
#include "../src/moho/UnitBlueprint.h"
#include "mapplacement_fixture.h"

namespace placement {
using namespace Moho;
struct Native {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    HeightMap heights{dim,dim};
    STIMap map{heights};
    RUnitBlueprint unit{"fixture",&spec};
    CSimResources resources;
    Native() {
        // Mark one synthetic terrain type as blocking.
        const_cast<std::array<bool,256>&>(map.BlockingTable())[9]=true;
        resources.Add(RESTYPE_Mass,{5,5,7,7});
        resources.Add(RESTYPE_Hydrocarbon,{9,8,11,10});
        auto owner=std::make_shared<STIMap>(heights);
        std::weak_ptr<STIMap> weak(owner);
        owner.reset();
        Check(weak.expired());
    }
    static SFootprint Make(const Footprint& f) {
        return {f.sx,f.sz,f.layers,f.flags,f.slope,f.minimum,f.maximum};
    }
    void Begin(const Sample& s) {
        std::memcpy(heights.Data(),s.heights,sizeof s.heights);
        heights.UpdateRanges({0,0,dim,dim});
        for (int z=0;z<dim;++z)
            for (int x=0;x<dim;++x) map.SetTerrainType(x,z,x==s.blockX && z==s.blockZ ? 9:0);
        map.SetWater(s.active,s.water);
        unit.mFootprint=Make(s.primary);
        auto& p=unit.mPhysics;
        p.mMaxGroundVariation=s.variation;
        p.mSkirtOffsetX=s.skirt[0]; p.mSkirtOffsetZ=s.skirt[1];
        p.mSkirtSizeX=s.skirt[2]; p.mSkirtSizeZ=s.skirt[3];
        p.mBuildOnLayerCaps=ELayer(s.layers);
        p.mBuildRestriction=ERuleBPUnitBuildRestriction(s.restriction);
        p.mMotionType=ERuleBPUnitMovementType(s.mobile);
    }
    void SampleAt(const Sample& s) {
        SOCellPos p{s.cell.x,s.cell.z};
        Word(Bits(map.TerrainSample(p.x,p.z)));
        for (auto* fp:{&s.primary,&s.alternate}) {
            Word(map.FootprintLayers(p,Make(*fp)));
            Word(map.CellLayers(p,Make(*fp)));
        }
    }
    void CheckRange(const Sample& s) {
        float a=0,b=0;
        Word(map.CheckSkirtEdges(unit,s.bounds,a,b));
        Word(Bits(a)); Word(Bits(b));
        Word(map.CheckSkirt(unit,s.bounds,a,b));
        Word(Bits(a)); Word(Bits(b));
    }
    void Build(const Sample& s,bool withArea) {
        BuildSite out{};
        const char* args[]{"fixture","/NoMaSs"};
        CommandLine options(s.noMass ? 2:1,args);
        Word(map.CanBuild(unit,Make(s.alternate),{s.center.x,s.center.z},resources,out,
                          s.allowWater,&options,withArea ? &s.overrideArea:nullptr));
        Point(out.position); Word(out.layers);
    }
    void Trace(const Sample& s) {
        draw::Ray ray{s.start,s.direction,0,64};
        SurfaceContact c{-3,-2,-1};
        Point(map.TraceHeightField(ray,&c));
        Point(map.TraceHeightField(ray));
        Word(Bits(c.time)); Word(Bits(c.reserved)); Word(c.kind);
    }
};
} // namespace placement

int main(int argc,char** argv) {
    return placement::Run<placement::Native>(argc>1?std::atoi(argv[1]):2048);
}
