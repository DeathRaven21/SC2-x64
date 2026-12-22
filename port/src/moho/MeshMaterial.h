#pragma once
#include "UnitSurface.h"

namespace Moho {
class MeshMaterial final : public UnitSurface {
public:
    unsigned firstIndex=0,indexCount=0,firstVertex=0,vertexCount=0;
    void Assign(const MeshMaterial&);                                         // 0x9da4a0
};

using MeshMaterialPtr=std::shared_ptr<MeshMaterial>;
using MeshMaterialSet=std::vector<MeshMaterialPtr>;
using MeshMaterialSets=std::vector<MeshMaterialSet>;

struct MeshMaterialOrder {
    bool operator()(const MeshMaterialPtr& a,const MeshMaterialPtr& b) const {
        return a->mode<b->mode;
    }
};
void SortMeshMaterials(MeshMaterialSet&,int budget);                          // 0x9e8330
} // namespace Moho
