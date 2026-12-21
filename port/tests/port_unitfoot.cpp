#include "ai_occupancy.h"
#include "unitfoot_fixture.h"
#include "../src/moho/PathObstacles.h"
#include "../src/moho/UnitLifecycle.h"

namespace unitfoot {
using namespace Moho;
struct Native {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    buildcheck::World world;
    Sim sim;
    RUnitBlueprint bp{"unit",&spec};
    Unit unit{&sim};
    std::unique_ptr<PathObstacles> paths;
    void Begin(Case& c) {
        world.Begin(sim,bp,c);
        paths=std::make_unique<PathObstacles>(std::vector<PathObstacles::Layer>{
            {16,16,c.costs[0]},{16,16,c.costs[1]}});
        world.paths.obstacles=paths.get();
        unit.mConstant.mBlueprint=&bp;
        unit.mVariable.mTransform28.position=c.pos;
        unit.mVariable.mUnknown117=c.alt;
        bp.mAltFootprint=occupancy::Make(c.alternate);
        bp.mNavigation.mCostStamp=c.stamp;
        bp.mPhysics.mOccupyRects=c.rects;
    }
    void Add(Case& c) {
        unit.AddPathBlocker();
        unit.mLifecycle->mFootprintMarked=c.marked;
    }
    void Remove() { unit.RemovePathBlocker(); }
    void CheckState(const Case& c) {
        auto& info=*unit.mLifecycle;
        c.Masks(paths->Count(),info.mObstacleInstalled+2*info.mFootprintMarked,world.view.dirty);
        world.view.dirty=false;
        for (auto* mask:{&world.terrain.ground,&world.terrain.water})
            for (U i=0;i<dim;++i) Word(mask->mBits[i*mask->mStride]);
    }
};
} // namespace unitfoot
int main(int argc,char** argv) {
    return unitfoot::Cases<unitfoot::Native>(argc,argv);
}
