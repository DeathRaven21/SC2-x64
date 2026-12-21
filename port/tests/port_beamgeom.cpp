#include "beamgeom_fixture.h"
#include "../src/moho/BeamGeometry.h"
#include <cstddef>

namespace beamgeom {
using namespace Moho;

void Test(const Case& c) {
    SWorldBeam beam;
    static_assert(offsetof(SWorldBeam,textures)==sizeof(c.values));
    std::memcpy(static_cast<void*>(&beam),c.values,sizeof(c.values));
    std::memcpy(beam.textureParameters,c.parameters,sizeof(c.parameters));
    beam.textureRepeat=c.repeat;
    beam.separateEnd=c.separate;
    Print(draw::Nlerp(beam.start[0].rotation,beam.start[1].rotation,c.time));
    Print(draw::TransformPoint(beam.start[0],beam.offset[0]));

    std::vector<BeamVertex> vertices;
    if (c.capacity) vertices.reserve(c.capacity);
    AppendBeam(beam,c.time,vertices);
    Check(vertices.size()==4);
    for (auto& v:vertices) Print(v);
    auto first=vertices.front();
    auto it=vertices.insert(vertices.begin()+c.index,first);
    Check(it==vertices.begin()+c.index);
    AppendBeam(beam,c.time,vertices);
    Check(vertices.size()==9);
    for (auto& v:vertices) Print(v);
}
} // namespace beamgeom
int main(int argc,char** argv) { return beamgeom::Run(argc,argv); }
