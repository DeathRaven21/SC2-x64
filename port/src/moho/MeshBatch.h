#pragma once
#include "MeshCache.h"
#include "UnitStreams.h"

namespace Moho::draw {
class MeshBatch {
public:
    static std::shared_ptr<MeshBatch> Create(const Mesh::Level*);             // 0x9ee120
    ~MeshBatch();                                                             // 0x9ec570
    void Reset() { streams.Reset(); }                                         // 0x9ecac0

    std::shared_ptr<RScmResource> geometry;
    unsigned vertices=0,indices=0,triangles=0,usedBones=0,unusedBones=0;
    unsigned staticLimit=0,skinnedLimit=0;
    std::vector<unsigned> boneMap;
    UnitStreams streams;
private:
    explicit MeshBatch(const Mesh::Level&);                                   // 0x9ec3a0
    bool Initialize(const Mesh::Level&,const gpg::gal::Device&);        // 0x9ec680
};
} // namespace Moho::draw
