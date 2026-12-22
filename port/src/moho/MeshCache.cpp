#include "MeshCache.h"
#include "ScmFactory.h"
#include "MeshBatch.h"
#include "SimVectorCount.h"
#include <algorithm>

namespace Moho {
bool MeshKey::operator<(const MeshKey& other) const {
    if (blueprint!=other.blueprint)
        return std::less<const RMeshBlueprint*>()(blueprint,other.blueprint);
    if (material!=other.material)
        return std::less<const UnitSurface*>()(material.get(),other.material.get());
    return animated<other.animated;
}

Mesh::Level::Level(Mesh& mesh,const RMeshBlueprintLOD& lod)
    : owner(&mesh),blueprint(std::make_shared<RMeshBlueprintLOD>(lod)) {
    geometry=GetScmResource(mesh.host,lod.mMeshName.c_str(),&mesh);
    if (!geometry) return;
    if (!mesh.levels.empty()) primary=mesh.levels.front()->geometry;
    if (!primary) primary=geometry;
    cutoff=lod.mLODCutoff;
    batch=draw::MeshBatch::Create(this);
}

Mesh::Level::~Level() { Reset(); }
void Mesh::Level::Reset() {
    geometry.reset();
    blueprint.reset();
    batch.reset();
    cutoff=1000.f;
}

void Mesh::InsertLevel(LevelList& list,std::size_t index,LevelPtr level) {
    if (index>list.size()) throw std::out_of_range("mesh LOD index");
    if (list.size()==list.capacity()) list.reserve(SimVectorAppendCapacity<4>(list.size()));
    list.insert(list.begin()+index,std::move(level));
}

Mesh::Mesh(ResourceFactoryHost& resources,const MeshKey& key)
    : host(resources),blueprint(nullptr) {
    if (key.blueprint) Load(*key.blueprint);
}

Mesh::~Mesh() {
    levels.clear();                                                            // 0x9df9c0
}

void Mesh::OnChanged(const char*) {
    Reset();
    if (blueprint) Load(*blueprint);
}

void Mesh::Load(const RMeshBlueprint& description) {
    levels.clear();
    blueprint=&description;
    for (auto& lod:blueprint->mLODs)
        InsertLevel(levels,levels.size(),std::make_unique<Level>(*this,lod));   // 0x9dfb10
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
