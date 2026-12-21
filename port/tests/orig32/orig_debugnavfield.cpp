#include "army_console.h"
#include "debug_draw.h"
#include "frustum.h"
#include "height_map.h"
#include "navigation_agent.h"
#include "../debugnavfield_fixture.h"

namespace debugnavfield {
using bvser32::Word;
struct Camera {
    U pad[0x360/4]{};
    planes32::Frustum world;
    float lod=1;
    gpg::Vector4 width{},scaled{};
};
static_assert(offsetof(Camera,scaled)==0x534);
struct Original {
    U sim[0xa08/4]{};
    armyconsole32::Slots slots{P(sim)};
    terrain32::Map heights;
    Camera camera;
    debugdraw::Queue q{};
    explicit Original(const Case& c) : heights(c.width,c.height) {
        c.Init(heights);
        camera.scaled=c.scale;
        auto& planes=camera.world.planes;
        planes.resize(c.count,{});
        for (U j=0;j<c.count;++j) planes.mStart[j]=c.planes[j];
        camera.world.Rebuild();
        Word(0x18ca52c)=P(sim);
        Word(0x18d697c+12)=0;
        slots[0]=c.debugPaths;
    }
    ~Original() {
        Word(0x18ca52c)=0;
        std::free(q.lines.begin);
        std::free(q.quads.begin);
    }
    void Draw(const Case& c) {
        nav32::Grid costs(c.width,c.height,c.costs.data());
        nav32::Grid flow(c.w,c.h,nullptr,U(std::uint16_t(c.ox))|(U(c.oz)<<16));
        nav32::Route route;
        flow.owner[2]=P(c.flow.data());                                         // directions at +0x18
        route.path[0x60/4]=P(costs.owner);
        route.path[0x68/4]=P(flow.owner);
        nav32::Write(P(route.path)+5,U(c.gx)|(U(c.gz)<<16));
        U level=0;
        while (int(Call(0x72cf80,{0,0,level}))<std::max(c.width,c.height)) ++level;
        U planes=(1u<<c.count)-1;
        U owner=P(costs.owner);
        for (U fn:{0x72cfe0,0x72d580}) {
            U data=fn==0x72cfe0 ? P(&owner):c.n%31==0 ? 0:P(&route.link);
            Call(fn,{},{0,0,level,level,level,planes,P(&camera),P(&heights),0,P(&q),data,floats::Bits(c.elevation)});
        }
        Print(q.lines.begin,q.lines.begin ? U(q.lines.end-q.lines.begin):0,
              q.quads.begin,q.quads.begin ? U(q.quads.end-q.quads.begin):0);
    }
};
} // namespace debugnavfield
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    Call(0x1076fc0);
    return debugnavfield::Run<debugnavfield::Original>(argc,argv);
}
