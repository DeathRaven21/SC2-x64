#include "MeshMaterial.h"
#include "GameSort.h"

namespace Moho {
void MeshMaterial::Assign(const MeshMaterial& source) {
    if (this==&source) return;
    file=source.file;
    technique=source.technique;
    defines=source.defines;
    state=source.state;
    textures=source.textures;
    // The destination keeps its cloud textures and all eight sampler names.
    lighting[0]=source.lighting[0];
    lighting[1]=source.lighting[1];
    firstIndex=source.firstIndex;
    indexCount=source.indexCount;
    firstVertex=source.firstVertex;
    vertexCount=source.vertexCount;
    passes=source.passes;
    blend=source.blend;
    alpha=source.alpha;
    animateUV=source.animateUV;
    mode=source.mode;
    setOrdinal=source.setOrdinal;
}

void SortMeshMaterials(MeshMaterialSet& set,int budget) {
    GameSort(set.begin(),set.end(),budget,MeshMaterialOrder{});
}
} // namespace Moho
