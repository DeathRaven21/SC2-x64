#include "../src/moho/STIMap.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/GeometreeCollision.h"
#include "mapsurface_fixture.h"

namespace surfacetest {
using namespace Moho;

void Test(HeightMap& m,const draw::Ray& ray,Vector3 a,Vector3 b) {
    static unsigned count;
    Scene c(count++,a,b);
    STIMap map(m);
    map.SetWater(c.wet,c.water);
    draw::Geometree tree(40,12,10);
    if (c.WithTree()) {
        const auto* p=c.mesh.bytes.data();
        if (!tree.ReadNodes(p,p+c.mesh.bytes.size())) std::abort();
        tree.mesh.baseVertex=tree.mesh.baseIndex=1;
        tree.mesh.vertices=c.mesh.vertices;
        tree.mesh.vertexCount=7;
        tree.mesh.stride=sizeof(lines::Vertex);
        tree.mesh.indices=c.mesh.indices;
        tree.mesh.indexCount=7;
        map.SetGeometry(&tree);
    }
    const auto& pos=ray.origin;
    SurfaceContact contact{-777,-999,123};
    Print(map.Bounds());
    Print(map.WaterElevation());
    Print(map.WaterElevation());
    Print(U(HasCoordinates(c.unusual)));
    Print(IntersectPlane(ray,c.plane,&contact));
    Print(contact);
    Print(map.TraceTerrain(ray,&contact));
    Print(contact);
    auto fallback=map.TraceTerrain(ray);
    Print(fallback);
    Print(map.TraceSurface(ray));
    float distance=0;
    bool hit=c.WithTree() && draw::IntersectLine(tree,pos,ray.direction,distance);
    Print(U(hit));
    auto top=map.TraceHighest(ray);
    if (hit) Print(top);
    else if (std::memcmp(&fallback,&top,sizeof top)) std::abort();
    Print(map.TraceSurfaceAt(pos));
    float terrain=0;
    auto surface=map.HighestAt(pos,terrain);
    Print(terrain);
    Print(surface);
    Print(map.HighestAt(pos));
    for (auto layer:layers) Print(map.UnitHeight(layer,pos,c.offset));
}
} // namespace surfacetest

int main(int argc,char** argv) {
    return heighttrace::Run<Moho::HeightMap,Moho::draw::Ray>(argc,argv,surfacetest::Test);
}
