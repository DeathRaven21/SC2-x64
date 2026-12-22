#include "TerrainDraw.h"
#include "DynamicLightStorage.h"
#include "ShaderPrograms.h"
#include "gpg/Renderer.h"
#include <cmath>

namespace Moho::draw {
TerrainLayer TerrainLayer::Depth(unsigned view,bool water,bool linear,bool visibility,
                                 gpg::gal::RenderTarget* fogIntel) {
    TerrainTargets inputs;
    inputs.fogIntel=fogIntel;
    auto phase=visibility?TerrainPhase::Visibility:linear?TerrainPhase::Depth:TerrainPhase::Z;
    return {view,phase,water,false,inputs};
}

TerrainLayer TerrainLayer::Opaque(unsigned view,const TerrainTargets& frame) {
    auto inputs=frame;
    inputs.depth=inputs.refraction=inputs.reflection=nullptr;
    auto phase=(inputs.decalDiffuse || inputs.decalNormal)?TerrainPhase::Decals:TerrainPhase::Base;
    return {view,phase,false,false,inputs};
}

TerrainLayer TerrainLayer::Blended(unsigned view) {
    return {view,TerrainPhase::Base,false,true,{}};
}

TerrainLayer TerrainLayer::Water(const TerrainTargets& frame) {
    auto inputs=frame;
    inputs.decalDiffuse=inputs.decalNormal=nullptr;
    return {0,TerrainPhase::Decals,true,false,inputs};
}

void TerrainLights::Query(const gpg::AxisAlignedBox& box,std::vector<const TerrainLight*>& out) const {
    BoundsTree::Results objects;
    tree.Query(box,objects,true);
    for (auto* obj:objects) {
        auto& light=*static_cast<const TerrainLight*>(obj);
        if (!light.affectsTerrain || std::fabs(light.radius)<1.e-6f) continue;
        InsertLightRecord<4>(out,out.size(),&light);                          // 0x9d6220
    }
}

template bool DrawTerrain(gpg::gal::Renderer&,ShaderPrograms&,ID3DDeviceResources&,
    TerrainRenderData&,const TerrainMesh&,const Camera&,unsigned,TerrainPhase,bool,bool,
    const TerrainTargets&,const TerrainLights*);
} // namespace Moho::draw
