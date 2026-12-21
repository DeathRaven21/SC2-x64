#include "TerrainMesh.h"
#include "Camera.h"
#include "MapGeometry.h"

namespace Moho {
namespace {
using namespace mapgeometry;

bool ReadMaterial(const MapSection& section,const Byte* p,TerrainMaterial& out) {
    auto text=[&](std::string& target,const Byte* slot,const char* fallback="") {
        const char* value=section.Read(slot)==~0u ? "" : section.String(slot);
        if (!value) return false;
        target=*value?value:fallback;
        return true;
    };
    if (!text(out.name,p) || !text(out.effect,p+4,"/effects/terrain.hlsl") ||
        !text(out.technique,p+8,"Terrain") || !text(out.state,p+20,"TerrainOpaqueState"))
        return false;
    unsigned count=section.Read(p+12);
    auto* defs=section.Array(p+16,count,8);
    if (count && !defs) return false;
    for (unsigned i=0;i<count;++i) {
        auto* name=section.String(defs+8*i);
        auto* value=section.String(defs+8*i+4);
        if (!name || !value) return false;
        out.defines.emplace_back(name,value);
        if (!_stricmp(name,"INFINITE_DISTANCE")) out.infinite=true;
        if (!_stricmp(name,"REFLECT")) out.reflect=true;
    }
    out.water=!_stricmp(out.technique.c_str(),"Water");
    if (out.water && !count) out.reflect=true;
    out.scrollU=LoadValue<float>(p+24);
    out.scrollV=LoadValue<float>(p+28);
    for (unsigned i=0;i<out.textures.size();++i) {
        auto* slot=p+32+4*i;
        if (section.Read(slot)!=~0u && !text(out.textures[i].emplace(),slot)) return false;
    }
    return true;
}
} // namespace

std::string TerrainMaterial::RnmSlice(unsigned index) const {
    if (!textures[10] || index>2) return {};
    auto path=*textures[10];
    auto pos=path.find(".dds");
    if (pos==std::string::npos) return {};
    path.insert(pos,std::string("_")+char('0'+index));
    return path;
}

std::vector<TerrainMaterial::Request> TerrainMaterial::TextureRequests() const {
    std::vector<Request> out;
    out.reserve(16);
    auto append=[&](unsigned i) {
        if (textures[i]) out.emplace_back(i,*textures[i]);
    };
    if (water) {
        for (unsigned i=0;i<6;++i) append(i);
    } else {
        for (unsigned i:{0,2,1,3,9}) append(i);
        if (textures[10])
            for (unsigned i=0;i<3;++i) out.emplace_back(10+i,RnmSlice(i));
    }
    for (unsigned i:{6,7,8}) append(i);
    out.emplace_back(13,textures[11].value_or("/textures/environment/defaultenvcube.dds"));
    out.emplace_back(14,textures[12].value_or("/textures/lights/default_light_ramp.dds"));
    out.emplace_back(15,"/textures/alpha_black.dds");
    return out;
}

void TerrainMaterial::AppendTextures(std::vector<std::string>& out) const {
    for (auto& request:TextureRequests()) out.push_back(std::move(request.second));
}

std::unique_ptr<TerrainMesh> TerrainMesh::Load(const gpg::Bdf& file,
                                                std::vector<std::string>* preloads) {
    if (file.Count()!=2 || file.Size(0)<20 || file.Size(1)<20) return {};
    MapSection section{file,file.Data(0),file.Size(0)};
    const auto* header=section.base;
    if (section.Read(header)!=6 || section.Read(file.Data(1))!=3) return {};
    unsigned count=section.Read(header+4);
    if (!count || count!=section.Read(header+12)) return {};
    auto* chunks=section.Array(header+8,count,108);
    auto* materials=section.Array(header+16,count,84);
    if (!chunks || !materials) return {};
    auto mesh=std::unique_ptr<TerrainMesh>(new TerrainMesh);
    if (!MeshBuffer(file,4,mesh->mVertices) || !MeshBuffer(file,12,mesh->mIndices)) return {};
    mesh->mChunks.reserve(count);
    Nodes nodes{section,{}};
    for (unsigned i=0;i<count;++i) {
        auto* p=chunks+108*i;
        auto& chunk=mesh->mChunks.emplace_back(section.Read(p),section.Read(p+4),LoadValue<float>(p+8));
        auto& tree=chunk.tree;
        auto& view=tree.mesh;
        view={mesh->mIndices.data(),mesh->mIndices.size(),mesh->mVertices.data(),
              mesh->mVertices.size(),sizeof(TerrainVertex),section.Read(p+12),section.Read(p+16)};
        tree.centroid=LoadValue<gpg::Vector3>(p+96);
        if (view.baseVertex>=view.vertexCount || view.baseIndex>=view.indexCount ||
            !nodes.Read(p+32,tree.root,view) || !tree.root) return {};
        // The first chunk of SC2_D3_004 overlaps the next chunk's index span.
        // The tree supplies the full range even across the next material's base.
        auto& root=*tree.root;
        const auto* first=view.indices+view.baseIndex+root.firstIndex;
        for (std::size_t j=0;j<3ull*root.triangles;++j)
            if (first[j]>=view.vertexCount-view.baseVertex) return {};
        if (!ReadMaterial(section,materials+84*i,chunk.material)) return {};
    }
    if (preloads)
        for (auto& chunk:mesh->mChunks) chunk.material.AppendTextures(*preloads);
    return mesh;
}

bool TerrainMesh::Cull(const draw::Camera& camera,gpg::Vector3 origin,unsigned view,bool& reflect) {
    draw::Camera distant({camera.pose.rotation,origin},camera.matrices.projection);
    bool water=false;
    for (auto& chunk:mChunks) {
        auto& ranges=chunk.visible.at(view);
        ranges.clear();
        const auto& material=chunk.material;
        const auto& frustum=material.infinite?distant.world:camera.world;
        chunk.tree.VisibleRanges(frustum,ranges,3000,500);
        if (!ranges.empty() && material.water) {
            water=true;
            if (material.reflect) reflect=true;
        }
    }
    return water;
}
} // namespace Moho
