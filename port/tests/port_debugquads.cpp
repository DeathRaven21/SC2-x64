#include "../src/moho/DebugDraw.h"
#include "debugquads_fixture.h"

namespace debugquads {
using namespace Moho::draw;
struct Native {
    HeightField field;
    DebugDraw q;
    explicit Native(const Terrain& map) : field{map.data,map.width,map.height} {}
    U Step(U n) { return U(GridStep(n)); }
    Vec Point(int x,int z) { return field.Point(x,z); }
    void Add(const Tile& tile) {
        auto* v=tile.corners;
        q.AddQuad(v[0],v[1],v[2],v[3],tile.color);
    }
    void Insert(U index,const Tile& tile) {
        auto* v=tile.corners;
        DebugDraw::Quad value{{v[0],v[1],v[2],v[3]},tile.color};
        auto it=q.quads.insert(q.quads.begin()+index,value);
        Check(it==q.quads.begin()+index);
    }
    void Trace() {
        for (auto& quad:q.quads) floats::Print(quad);
        q.Clear();
        Check(q.quads.empty());
    }
};
} // namespace debugquads

int main(int argc,char** argv) { return debugquads::Run<debugquads::Native>(argc,argv); }
