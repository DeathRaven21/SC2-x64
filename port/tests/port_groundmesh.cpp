#include "../src/moho/GroundDecalMesh.h"
#include "../src/moho/DecalBuffer.h"
#include "groundmesh_fixture.h"

namespace groundmesh {
using namespace Moho;
void Test(const Sample& s) {
    SDecalInfo info;
    info.mPosition=s.position;
    info.mSize=s.size;
    info.mRotation=s.rotation;
    info.mSortOrder=s.order;
    info.mExpires=s.expires;
    if (s.diffuse) info.mTextures[0]="D.DDS";
    if (s.normal) info.mTextures[1]="N.dds";
    std::vector<TerrainVertex> data(s.vertices.size());
    std::memcpy(data.data(),s.vertices.data(),sizeof(Vertex)*s.vertices.size());
    std::vector<TerrainMesh::Chunk> chunks;
    auto& tree=chunks.emplace_back(40,12,10).tree;
    tree.mesh={s.indices.data(),s.indices.size(),data.data(),data.size(),sizeof(TerrainVertex)};
    tree.root=std::make_unique<draw::Geometree::Node>();
    auto& node=*tree.root;
    node.box={{-3,-1,-3},{3,1,3}};
    node.renderLeaf=node.collisionLeaf=1;
    node.minVertex=node.firstIndex=0;
    node.maxVertex=8;
    node.triangles=8;
    draw::GroundDecalMesh decal;
    if (!decal.Project(info,data,chunks)) { std::printf("empty"); return; }
    Show(&decal.key,12);
    Show(&decal.box,60);
    Show(decal.indices.data(),U(decal.indices.size())*2);
    Show(decal.vertices.data(),U(decal.vertices.size()));
}
} // namespace groundmesh
int main(int argc,char** argv) { return groundmesh::Run(argc,argv,groundmesh::Test); }
