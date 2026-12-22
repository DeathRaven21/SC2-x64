#include "../src/moho/GroundDecalVertex.h"
#include "../src/moho/GroundDecalMesh.h"
#include "../src/moho/DecalBuffer.h"
#include "groundvertices_fixture.h"

namespace groundmesh {
using namespace Moho;
struct Native {
    draw::ProjectedDecalVertices v;
    void Reserve(U n) { draw::ReserveDecalVertices(v,n); }
    void Append(const RawVertex& raw) {
        draw::ProjectedDecalVertex value;
        std::memcpy(&value,&raw,sizeof(value));
        draw::AppendDecalVertex(v,value);
    }
    void Insert(U at,U source) {
        auto* entry=draw::InsertDecalVertex(v,at,v[source]);
        Check(entry==v.data()+at);
    }
    void Trace() { groundmesh::Trace(U(v.size()),U(v.capacity()),v.data()); }
    static void Limits() {
        Native d;
        try { d.Reserve(0x35e50d8); }
        catch (const std::length_error& e) {
            Check(!std::strcmp(e.what(),"vector<T> too long") && d.v.empty());
            return;
        }
        std::abort();
    }
    void Wide(const Sample& s) {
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
        node.maxVertex=U(data.size()-1);
        node.triangles=U(s.indices.size()/3);
        draw::GroundDecalMesh decal;
        Check(decal.Project(info,data,chunks));
        WideTrace(decal.indices.data(),U(decal.indices.size()),decal.vertices.data(),
                  decal.VertexCount(),decal.Stride());
    }
};
} // namespace groundmesh
int main(int argc,char** argv) { return groundmesh::Cases<groundmesh::Native>(argc,argv); }
