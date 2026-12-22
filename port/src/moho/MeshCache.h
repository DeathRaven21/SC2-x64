#pragma once
#include "MeshMaterial.h"
#include "ResourceManager.h"
#include "ScmResource.h"
#include <map>

namespace Moho {
namespace draw { class MeshBatch; }

struct MeshKey {
    const RMeshBlueprint* blueprint;
    MeshMaterialPtr material;
    bool animated;
    bool operator<(const MeshKey&) const;                                     // 0x9d9cb0
};

// A mesh is shared by render instances with matching blueprint, optional
// material override and animation mode. Its resource host belongs to the
// session. The watcher is detached before a changed mesh is loaded again.
class Mesh final : public ResourceWatcher {
public:
    struct Level {
        Level()=default;
        Level(Mesh&,const RMeshBlueprintLOD&,const MeshMaterial* = nullptr);   // 0x9ddc70
        Level(Mesh&,std::shared_ptr<RScmResource>,const MeshMaterial*);        // 0x9dddd0
        ~Level();                                                              // 0x9de5f0
        void Reset();                                                         // 0x9df330
        Mesh* owner=nullptr;
        std::shared_ptr<RMeshBlueprintLOD> blueprint;
        std::shared_ptr<RScmResource> geometry,primary;
        MeshMaterialSets materials;
        std::shared_ptr<draw::MeshBatch> batch;
        float cutoff=1000;
        bool last=false;
    };
    using LevelPtr=std::unique_ptr<Level>;
    using LevelList=std::vector<LevelPtr>;
    static void InsertLevel(LevelList&,std::size_t,LevelPtr);                  // 0x9e5950

    Mesh(ResourceFactoryHost&,const MeshKey&);                                // 0x9df4e0
    Mesh(std::shared_ptr<RScmResource>,const MeshMaterial*,float cutoff);     // 0x9df5c0
    ~Mesh() override;                                                          // 0x9df700
    void OnChanged(const char*) override;                                     // 0x9dfe70
    void ResetStreams(bool release);
    unsigned MaxBones() const;                                                // 0x9df950
    const RMeshBlueprint* Blueprint() const { return blueprint; }
    const auto& Levels() const { return levels; }
private:
    void Load(const RMeshBlueprint&,const MeshMaterial* = nullptr);           // 0x9dfa20
    ResourceFactoryHost* host=nullptr;
    const RMeshBlueprint* blueprint=nullptr;
    LevelList levels;
};

class MeshCache {
    using Index=std::map<MeshKey,std::weak_ptr<Mesh>>;
    std::shared_ptr<Index> entries=std::make_shared<Index>();
public:
    struct Deleter {
        std::weak_ptr<Index> index;
        Index::iterator position;
        void operator()(Mesh*) const;                                         // 0x9ea350
    };
    MeshCache()=default;
    MeshCache(const MeshCache&)=delete;
    MeshCache& operator=(const MeshCache&)=delete;
    std::shared_ptr<Mesh> Find(const MeshKey&) const;                         // 0x9e7a20
    std::shared_ptr<Mesh> Get(ResourceFactoryHost&,const MeshKey&);           // 0x9e6f40
    std::size_t Size() const { return entries->size(); }
    static void CheckCount(std::size_t);                                      // 0x9e7ee0
};
} // namespace Moho
