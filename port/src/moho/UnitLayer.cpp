#include "UnitLayer.h"
#include "BuildOccupancy.h"
#include "Sim.h"
#include "SimArmy.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitMotion.h"
#include <limits>
#include <stdexcept>

namespace Moho {
ELayer ResolveEntityLayer(const Entity& entity,const gpg::Vector3& pos,ELayer previous) {
    auto* sim=entity.mSim;
    auto* fp=entity.GetFootprint();
    if (!sim || !sim->mMap || !sim->mOccupancy || !fp)
        throw std::logic_error("entity layer requires terrain, occupancy and footprint");
    auto layers=sim->mOccupancy->CenterLayers({pos.x,pos.z},*fp);
    const bool experimental=entity.HasCategory("EXPERIMENTAL");
    const bool ferry=entity.HasCategory("FERRYBEACON");
    const bool structure=entity.HasCategory("STRUCTURE");
    if (previous&layers) return previous;
    if (layers&LAYER_Air) return previous==LAYER_None ? LAYER_Air:previous;
    auto& map=*sim->mMap;
    if (!(map.WaterElevation()>map.TerrainHeight(pos.x,pos.z))) return LAYER_Land;

    constexpr float none=std::numeric_limits<float>::infinity();
    auto* unit=dynamic_cast<const Unit*>(&entity);
    float height=unit && unit->HasUnitMotion() ? unit->mUnitMotion->mSurfaceOffset : none;
    if ((fp->mOccupancyCaps&LAYER_Sub) && (height<0 || (!experimental && height==none)))
        return LAYER_Sub;
    if ((fp->mOccupancyCaps&LAYER_Water) || ferry ||
        (entity.mArmy && entity.mArmy->mVariable.mUnknown10D && structure)) return LAYER_Water;
    return LAYER_Seabed;
}

ELayer ResolveUnitLayer(const Unit& unit,const gpg::Vector3& pos,ELayer previous) {
    return ResolveEntityLayer(unit,pos,previous);
}
} // namespace Moho
