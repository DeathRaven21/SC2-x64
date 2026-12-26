#pragma once
#include "MapGeometry.h"

namespace Moho::mapgeometry {
// Collision2 files store a position-only mesh in section zero. Keep its
// buffers and the tree alive together when the simulation copies the map.
inline bool ReadCollision(const gpg::Bdf& file,std::shared_ptr<const draw::Geometree>& output) {
    if (!file.Count() || file.Size(0)<24) return false;
    MapSection section{file,file.Data(0),file.Size(0)};
    const auto* header=section.base;
    if (section.Read(header)!=1) return false;
    if (section.Read(header+20)==~0u) return true;
    auto* record=section.Array(header+20,1,108);
    auto nv=section.Read(header+4),ni=section.Read(header+12);
    auto* vertices=section.Array(header+8,nv,12);
    auto* indices=section.Array(header+16,ni,4);
    if (!record || !vertices || !indices) return false;

    struct Collision {
        Tree tree{0,0,0};
        std::vector<gpg::Vector3> vertices;
        std::vector<std::uint32_t> indices;
    };
    auto data=std::make_shared<Collision>();
    static_assert(sizeof(gpg::Vector3)==12);
    data->vertices.resize(nv);
    data->indices.resize(ni);
    std::memcpy(data->vertices.data(),vertices,std::size_t(nv)*12);
    std::memcpy(data->indices.data(),indices,std::size_t(ni)*4);
    auto& tree=data->tree;
    tree.renderThreshold=section.Read(record);
    tree.collisionThreshold=section.Read(record+4);
    tree.maxDiagonal=LoadValue<float>(record+8);
    auto& mesh=tree.mesh;
    mesh.baseVertex=section.Read(record+12);
    mesh.baseIndex=section.Read(record+16);
    if (mesh.baseVertex>=nv || mesh.baseIndex>=ni) return false;
    for (auto i=mesh.baseIndex;i<ni;++i)
        if (data->indices[i]>=nv-mesh.baseVertex) return false;
    mesh.vertices=data->vertices.data();
    mesh.vertexCount=nv;
    mesh.stride=12;
    mesh.indices=data->indices.data();
    mesh.indexCount=ni;
    tree.centroid=LoadValue<gpg::Vector3>(record+96);
    Nodes nodes{section,{}};
    if (!nodes.Read(record+32,tree.root,mesh)) return false;
    output=std::shared_ptr<const Tree>(data,&tree);
    return true;
}
} // namespace Moho::mapgeometry
