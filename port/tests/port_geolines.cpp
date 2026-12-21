#include "geolines_fixture.h"
#include "../src/moho/GeometreeCollision.h"

namespace lines {
using namespace Moho::draw;
void Test(const Case& c) {
    floats::Print(TriangleArea(c.sides.x,c.sides.y,c.sides.z));
    std::printf("%d ",Intersects(c.box,c.tri,c.normal));
    Box3f box{c.center,{c.axis[0],c.axis[1],c.axis[2]},c.extent};
    std::printf("%d%d ",Overlaps(c.box,box),Intersects(box,c.tri,c.normal));
    float d=123;
    bool hit=IntersectLine(c.box,c.origin,c.inverse,d);
    Result(hit,d);
    hit=IntersectLine(c.tri,c.origin,c.direction,d);
    Result(hit,d);

    Geometree tree(40,12,10);
    const auto* p=c.bytes.data();
    if (!tree.ReadNodes(p,p+c.bytes.size())) std::abort();
    tree.mesh.baseVertex=tree.mesh.baseIndex=1;
    tree.mesh.indices=c.indices;
    tree.mesh.indexCount=7;
    tree.mesh.stride=sizeof(Vertex);
    tree.mesh.vertexCount=7;
    hit=IntersectLine(tree,c.origin,c.direction,d);
    Result(hit,d);
    std::vector<unsigned> output{44,99};
    unsigned low=~0u,high=0;
    auto collect=[&]() {
        CollectTriangles(tree,box,output,low,high);
        std::printf("%u,%u ",low,high);
        for (auto v:output) std::printf("%u,",v);
    };
    collect();
    tree.mesh.vertices=c.vertices;
    collect();
    hit=IntersectLine(tree,c.origin,c.direction,d);
    Result(hit,d);
    std::puts("");
}
}
int main(int argc,char** argv) { return lines::Run(argc,argv); }
