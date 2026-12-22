#include "MeshCache.h"
#include "ScmFactory.h"
#include "MeshBatch.h"
#include "MeshMaterialVector.h"
#include "MeshRenderer.h"
#include "CommandMarkers.h"
#include "D3DDevice.h"
#include "ShaderPrograms.h"
#include "SimVectorCount.h"
#include <algorithm>

namespace Moho {
bool MeshKey::operator<(const MeshKey& other) const {
    if (blueprint!=other.blueprint)
        return std::less<const RMeshBlueprint*>()(blueprint,other.blueprint);
    if (material!=other.material)
        return std::less<const MeshMaterial*>()(material.get(),other.material.get());
    return animated<other.animated;
}

namespace {
// Version 6 introduced per-section index and vertex ranges. Older files
// use only the first material, even when the LOD lists several sets.
void BindMaterials(Mesh::Level& level,const MeshMaterial* replacement) {       // 0x9de750
    const auto* lod=level.blueprint.get();
    const std::size_t count=lod ? lod->mMaterialSets.size() : 1;
    auto& sets=level.materials;
    for (std::size_t i=0;i<count;++i)
        InsertMeshMaterialSet(sets,i,{});
    if (sets.empty()) return;

    auto& device=CD3DDevice::Get();
    auto* textures=device.GetResources();
    auto* shaders=dynamic_cast<ShaderPrograms*>(device.GetShaders());
    if (!textures || !shaders) return;
    auto prepare=[&](std::size_t set,std::size_t part) -> MeshMaterialPtr {
        auto material=std::make_shared<MeshMaterial>();
        if (replacement || !lod) {
            material->Prepare(draw::CommandMarkers::Material({},{}),*textures,*shaders);
            if (replacement) material->Assign(*replacement);
        } else {
            const auto& source=lod->mMaterialSets[set].mMaterials;
            if (source.empty()) return {};
            material->Prepare(source[std::min(part,source.size()-1)],*textures,*shaders,level.owner);
        }
        return material;
    };

    const auto& header=level.geometry->Header();
    if (header.version>5) {
        const auto& parts=level.geometry->Materials();
        for (std::size_t i=0;i<sets.size();++i) {
            auto& set=sets[i];
            for (std::size_t j=0;j<parts.size();++j) {
                const auto& part=parts[j];
                auto material=prepare(i,j);
                if (!material) break;
                material->firstIndex=part.firstIndex;
                material->indexCount=part.triangles*3;
                material->firstVertex=part.firstVertex;
                material->vertexCount=part.vertices;
                if (lod) material->setOrdinal=lod->mOrdinal;
                InsertMeshMaterial(set,j,std::move(material));
            }
        }
    } else {
        auto material=prepare(0,0);                                            // 0x9dbe00
        if (!material) return;
        if (!lod) material->firstIndex=material->firstVertex=0;
        material->indexCount=header.indices;
        material->vertexCount=header.vertices;
        InsertMeshMaterial(sets.front(),0,std::move(material));
    }

    const auto& paths=draw::MeshRenderer::Get().Lighting();
    for (auto& set:sets) {
        for (auto& material:set) {
            auto& lighting=material->lighting;
            for (std::size_t i=0;i<lighting.size();++i)
                if (!lighting[i]) lighting[i]=textures->LoadTexture(paths[i].c_str(),nullptr,i<2);
        }
        SortMeshMaterials(set,int(set.size()));
    }
}
} // namespace

Mesh::Level::Level(Mesh& mesh,const RMeshBlueprintLOD& lod,const MeshMaterial* replacement)
    : owner(&mesh),blueprint(std::make_shared<RMeshBlueprintLOD>(lod)) {
    if (!mesh.host) return;
    geometry=GetScmResource(*mesh.host,lod.mMeshName.c_str(),&mesh);
    if (!geometry) return;
    if (!mesh.levels.empty()) primary=mesh.levels.front()->geometry;
    if (!primary) primary=geometry;
    cutoff=lod.mLODCutoff;
    BindMaterials(*this,replacement);
    batch=draw::MeshBatch::Create(this);
}

Mesh::Level::Level(Mesh& mesh,std::shared_ptr<RScmResource> source,const MeshMaterial* replacement)
    : owner(&mesh),geometry(std::move(source)) {
    if (!geometry) return;
    BindMaterials(*this,replacement);
    batch=draw::MeshBatch::Create(this);
}

Mesh::Level::~Level() { Reset(); }
void Mesh::Level::Reset() {
    geometry.reset();
    blueprint.reset();
    materials.clear();
    batch.reset();
    cutoff=1000.f;
}

void Mesh::InsertLevel(LevelList& list,std::size_t index,LevelPtr level) {
    if (index>list.size()) throw std::out_of_range("mesh LOD index");
    if (list.size()==list.capacity()) list.reserve(SimVectorAppendCapacity<4>(list.size()));
    list.insert(list.begin()+index,std::move(level));
}

Mesh::Mesh(ResourceFactoryHost& resources,const MeshKey& key)
    : host(&resources) {
    if (key.blueprint) Load(*key.blueprint,key.material.get());
}

Mesh::Mesh(std::shared_ptr<RScmResource> source,const MeshMaterial* replacement,float cutoff) {
    auto level=std::make_unique<Level>(*this,std::move(source),replacement);
    level->cutoff=cutoff;
    InsertLevel(levels,0,std::move(level));                                    // 0x9dfd00
}

Mesh::~Mesh() {
    levels.clear();                                                            // 0x9df9c0
}

void Mesh::OnChanged(const char*) {
    Reset();
    if (blueprint) Load(*blueprint);
}

void Mesh::Load(const RMeshBlueprint& description,const MeshMaterial* replacement) {
    levels.clear();
    blueprint=&description;
    for (auto& lod:blueprint->mLODs)
        InsertLevel(levels,levels.size(),std::make_unique<Level>(*this,lod,replacement)); // 0x9dfb10
    if (!levels.empty()) levels.back()->last=true;
}

void Mesh::ResetStreams(bool release) {
    for (auto& level:levels) {
        if (release) level->batch.reset();                                     // 0x9dfee0
        else if (level->batch) level->batch->Reset();                          // 0x9dff60
    }
}

unsigned Mesh::MaxBones() const {
    unsigned count=0;
    for (auto& level:levels) if (level->geometry)
        count=std::max(count,unsigned(level->geometry->UsedBones().size()));
    return count;
}

void MeshCache::Deleter::operator()(Mesh* mesh) const {
    // Erase the weak entry first. Releasing the key can drop the last
    // material reference. A surviving instance may outlive its renderer.
    if (auto cache=index.lock()) cache->erase(position);
    delete mesh;
}

void MeshCache::CheckCount(std::size_t count) {
    if (count>=0x9249248u) throw std::length_error("map/set<T> too long");
}

std::shared_ptr<Mesh> MeshCache::Find(const MeshKey& key) const {
    auto it=entries->find(key);
    return it==entries->end()?std::shared_ptr<Mesh>{}:it->second.lock();
}

std::shared_ptr<Mesh> MeshCache::Get(ResourceFactoryHost& host,const MeshKey& key) {
    if (!key.blueprint) return {};
    if (auto mesh=Find(key)) return mesh;
    CheckCount(entries->size());
    auto value=std::make_unique<Mesh>(host,key);
    auto [it,created]=entries->try_emplace(key);                                // 0x9e7ae0
    if (!created) return it->second.lock();
    auto mesh=std::shared_ptr<Mesh>(value.release(),Deleter{entries,it});
    it->second=mesh;
    return mesh;
}
} // namespace Moho
