#include "../src/moho/DebugNavField.h"
#include "../src/moho/Camera.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/NavigationRouteState.h"
#include "debugnavfield_fixture.h"

namespace debugnavfield {
using namespace Moho;
struct Native {
    HeightMap heights;
    draw::Camera camera;
    draw::DebugDraw q;
    explicit Native(const Case& c) : heights(c.width,c.height) {
        c.Init(heights);
        camera.scaled=c.scale;
        camera.world.planes.resize(c.count,{});
        for (unsigned j=0;j<c.count;++j) camera.world.planes.begin()[j]=c.planes[j];
        camera.world.Rebuild();
    }
    void Draw(const Case& c) {
        PathGrid costs{std::uint16_t(c.width),std::uint16_t(c.height),{},c.costs.data()};
        PathGrid flow{std::uint16_t(c.w),std::uint16_t(c.h),
                      {std::int16_t(c.ox),std::int16_t(c.oz)},c.flow.data()};
        NavigationRouteState route;
        route.mCosts=&costs;
        route.mPreviousDirections=&flow;
        route.mGoalCell={std::int16_t(c.gx),std::int16_t(c.gz)};
        DebugNavField field{heights,camera,q};
        field.Costs(costs);
        field.Flow(c.n%31==0 ? nullptr:&route,c.elevation,c.debugPaths);
        Print(q.lines.data(),unsigned(q.lines.size()),q.quads.data(),unsigned(q.quads.size()));
    }
};
} // namespace debugnavfield
int main(int argc,char** argv) { return debugnavfield::Run<debugnavfield::Native>(argc,argv); }
