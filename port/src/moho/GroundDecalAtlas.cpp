#include "GroundDecalAtlas.h"
#include "MapGeometry.h"
#include "gpg/GraphicsDevice.h"
#include "gpg/GraphicsBuffer.h"
#include <cstring>

namespace Moho::draw {
using namespace gpg::gal;

namespace {
bool Consistent(const Geometree::Node& node,const Geometree::Mesh& mesh) {
    if (node.maxVertex>=mesh.vertexCount) return false;
    auto* first=mesh.indices+node.firstIndex;
    for (unsigned i=0;i<3*node.triangles;++i)
        if (first[i]<node.minVertex || first[i]>node.maxVertex) return false;
    return (!node.left || Consistent(*node.left,mesh)) &&
           (!node.right || Consistent(*node.right,mesh));
}
} // namespace

void GroundDecalAtlas::Reset() {
    tree=Geometree{0,0,0};
    vertices.clear();
    indices.clear();
    visible.clear();
    paths={};
    sheets={};
    ib.reset();
    vb.reset();
}

bool GroundDecalAtlas::Load(gpg::BdfIO& input,const char* name,
                            std::vector<std::string>* preloads) {               // 0xa95f20
    Reset();
    gpg::Bdf file(input);
    std::int64_t ticks=0;
    unsigned bytes=0;
    if (!name || file.Load(name,ticks,bytes)!=gpg::Bdf::Ok || !Read(file,preloads)) {
        Reset();
        return false;
    }
    return true;
}

bool GroundDecalAtlas::Read(const gpg::Bdf& file,std::vector<std::string>* preloads) {
    using namespace mapgeometry;
    if (file.Count()!=2 || file.Size(0)<16 || file.Size(1)<20) return false;
    MapSection section{file,file.Data(0),file.Size(0)};
    auto* header=section.base;
    if (section.Read(header)!=3 || section.Read(file.Data(1))!=1) return false;
    for (unsigned slot=0;slot<2;++slot) {
        auto* p=header+4+4*slot;
        if (section.Read(p)==~0u) continue;
        const char* value=section.String(p);
        if (!value) return false;
        paths[slot]=value;
    }
    if (section.Read(header+12)!=~0u) {                                         // 0xa18eb0
        auto* p=section.Array(header+12,1,108);
        if (!p || !MeshBuffer(file,4,vertices) || !MeshBuffer(file,12,indices)) return false;
        tree=Geometree(section.Read(p),section.Read(p+4),LoadValue<float>(p+8));
        tree.centroid=LoadValue<gpg::Vector3>(p+96);
        auto& view=tree.mesh;
        view={indices.data(),indices.size(),vertices.data(),vertices.size(),sizeof(Vertex),
              section.Read(p+12),section.Read(p+16)};
        // DrawIndexed uses absolute indices and a zero base vertex here.
        Nodes nodes{section,{}};
        if (view.baseIndex || view.baseVertex || !nodes.Read(p+32,tree.root,view) || !tree.root)
            return false;
        if (!Consistent(*tree.root,view)) return false;
    }
    // 0xa18dc0. Empty maps still contribute any non-null preload slots.
    if (preloads)
        for (unsigned i=0;i<2;++i)
            if (section.Read(header+4+4*i)!=~0u) preloads->push_back(paths[i]);
    return true;
}

bool GroundDecalAtlas::Upload(Device& renderer,ID3DDeviceResources& resources) {
    if (vb || !tree.root) return true;
    for (unsigned i=0;i<2;++i) {
        if (paths[i].empty()) continue;
        auto& sheet=sheets[i];
        sheet=resources.LoadTexture(paths[i].c_str(),nullptr,true);
        if (!sheet) return false;
        sheet->GetTexture();
    }

    // 0xa1a189. The packed path always carries 32-bit indices, even when
    // a small map could have addressed every vertex with a 16-bit index.
    IndexBufferContext desc(unsigned(indices.size()));
    desc.format=2;
    auto index=renderer.CreateIndexBuffer(desc);
    if (!index) return false;
    auto* dst=index->Lock(0,0,0);
    if (!dst) return false;
    std::memcpy(dst,indices.data(),indices.size()*sizeof(std::uint32_t));
    index->Unlock();
    auto vertex=renderer.CreateVertexBuffer({1,unsigned(vertices.size()),sizeof(Vertex),1});
    if (!vertex) return false;
    dst=vertex->Lock(0,0,0);
    if (!dst) return false;
    std::memcpy(dst,vertices.data(),vertices.size()*sizeof(Vertex));
    vertex->Unlock();
    ib=std::move(index);
    vb=std::move(vertex);
    return true;
}

void GroundDecalAtlas::Cull(const Frustum& frustum) {
    visible.clear();
    tree.VisibleRanges(frustum,visible,1500,250);
}
} // namespace Moho::draw
