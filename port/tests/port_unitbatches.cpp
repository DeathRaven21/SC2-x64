#include "unitbatches_fixture.h"
#include "../src/moho/UnitBatches.h"

namespace unitbatches {
struct Recorder {
    void SetVertexBuffer(U slot,U id,U n,U first) { Stream(slot,id,n,first); }
    void DrawIndexed(const gpg::gal::DrawIndexedContext& c) {
        Indexed(c.topology,c.minVertex,c.vertexCount,c.indexCount,c.firstIndex,c.baseVertex);
    }
};
void Test(const Case& t) {
    Recorder sink;
    Moho::draw::DrawUnitBatches(sink,Matrices,10u,20+t.slot,t.uv?30+t.section:0u,palette.data(),
                                t.count,t.limit,t.skin?t.bones:1,t.total,t.first,t.indices,t.low,t.vertices);
}
} // namespace unitbatches

int main(int argc,char** argv) { return unitbatches::Run(argc,argv,unitbatches::Test); }