#pragma once
#include "MeshMaterial.h"
#include "UnitSubmission.h"

namespace Moho::draw {
// 0x9df3a0 / 0x9df3f0 dispatch the requested color set or the first
// depth set. A deferred texture may resolve during Ready(), so the
// material's pass filters must follow the readiness check.
template<class Commands>
bool DrawMeshSections(const MeshMaterialSets& sets,int requested,bool depth,
                      int blendFilter,Commands& commands) {
    if (sets.empty()) return false;
    auto& materials=sets[UnitMaterialSet(requested,sets.size(),depth)];
    if (!commands.Begin(materials)) return true;
    unsigned type=0;
    for (std::size_t i=0;i<materials.size();++i) {
        auto material=materials[i];
        if (!material || !material->Ready()) continue;
        if (depth && (material->blend || material->mode<2)) continue;
        if (blendFilter>=0 && material->blend!=blendFilter) continue;
        const auto& layout=commands.Layout(material->animateUV);
        if (!layout) return false;
        if (type!=layout->Type()) {
            if (!commands.SetLayout(layout)) return false;
            type=layout->Type();
        }
        if (!commands.Apply(*material,type)) return false;
        // Color indexes the UV stream by the animation flag. Depth
        // passes the material's position in the sorted set instead.
        auto stream=depth ? unsigned(i) : unsigned(material->animateUV);
        commands.Draw(*material,stream);
    }
    return true;
}
} // namespace Moho::draw
