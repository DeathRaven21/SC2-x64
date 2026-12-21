#include "EntityMesh.h"
#include "Entity.h"
#include "EntitySpatial.h"
#include "GameRules.h"
#include "MeshBlueprint.h"
#include "ResourceManager.h"
#include "ScmFactory.h"
#include <stdexcept>

namespace Moho {
namespace {
constexpr std::size_t maxMeshLods=0xffffffffu/8;
void Dirty(Entity& e) {
    if (e.mDirty.Empty() && e.mSim) e.mDirty.MoveToTailOf(&e.mSim->mDirty);
}
} // namespace

void ReserveMeshLods(EntitySpatialState& state,std::size_t count) {
    if (count>maxMeshLods) throw std::length_error("vector<T> too long");      // 0x764f90
    state.lods.reserve(count);
}

std::shared_ptr<RScmResource>& InsertMeshLod(EntitySpatialState& state,std::size_t index,
                                            const std::shared_ptr<RScmResource>& resource) {
    auto& list=state.lods;
    if (index==list.size() && index<list.capacity()) return list.emplace_back(resource);
    // Reallocation copies the inserted owner before the old prefix and suffix.
    return *InsertWeakRecords<maxMeshLods>(list,index,1,resource);              // 0x764cf0
}

std::shared_ptr<RScmResource> FirstMeshResource(const RMeshBlueprint& mesh,ResourceFactoryHost& host) {
    for (const auto& lod:mesh.mLODs) {
        if (lod.mMeshName.empty()) continue;
        if (auto resource=GetScmResource(host,lod.mMeshName.c_str())) return resource;
    }
    return {};
}

void SetEntityMesh(Entity& e,const RResId& id,RMeshBlueprint* fallback,bool,int setting,
                   ResourceFactoryHost* host) {
    auto& state=e.mVariable;
    if (id.mName.empty()) {
        state.mScmResource.reset();
        state.mMesh=nullptr;
    } else {
        if (!e.mSim || !e.mSim->mRules) throw std::logic_error("entity mesh needs simulation rules");
        auto* mesh=e.mSim->mRules->FindMesh(id);
        if (!mesh) return;
        mesh->mUnknown84=setting;
        if (!host) host=&ResourceManager::Get();
        state.mScmResource=FirstMeshResource(*mesh,*host);
        if (state.mScmResource) {
            state.mMesh=mesh;
            // This pass always starts at LOD 1. If LOD 0 failed to load,
            // the primary resource can therefore be retained a second time.
            for (std::size_t i=1;i<mesh->mLODs.size();++i) {
                const auto& name=mesh->mLODs[i].mMeshName;
                if (name.empty()) continue;
                if (auto resource=GetScmResource(*host,name.c_str())) {
                    if (!e.mSpatial) e.mSpatial=std::make_unique<EntitySpatialState>();
                    InsertMeshLod(*e.mSpatial,e.mSpatial->lods.size(),resource); // 0x7628a0
                }
            }
        } else if (fallback) {
            state.mScmResource=FirstMeshResource(*fallback,*host);
            if (state.mScmResource) state.mMesh=fallback;
        }
        // Failed resource lookup leaves the previous blueprint pointer intact.
    }
    Dirty(e);
}

void SetEntityDisplayFlag(Entity& e,bool value) {
    e.mVariable.mUnknown119=value;
    Dirty(e);
}

int EntitySetting1D8(const Entity& e) { return e.mUnknown1D8; }
bool EntityFlag2B4(const Entity& e) { return e.mUnknown2B4; }
} // namespace Moho
