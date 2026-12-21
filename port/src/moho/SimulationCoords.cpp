#include "SimulationCoords.h"
#include "STIMap.h"
#include "HeightMap.h"
#include "GridLine.h"
#include <cstring>

namespace Moho {

double STIMap::TerrainHeight(float x,float z) const {
    return Heights().View().Sample(x,z);
}

float STIMap::SurfaceHeight(float x,float z) const {
    float y=float(TerrainHeight(x,z));
    return mWater && mWaterElevation>y ? mWaterElevation:y;
}

double STIMap::LayerHeight(float x,float z,int layers) const {
    // The seabed branch retains the sampler's full x87 result.
    return layers&LAYER_Seabed ? TerrainHeight(x,z):SurfaceHeight(x,z);
}

const SOCellPos& SOCellPos::Invalid() {
    static const SOCellPos invalid{INT16_MIN,INT16_MIN};
    return invalid;
}

SOCellPos SOCellPos::FromCenter(SCoordsVec2 center,int sizeX,int sizeZ) {
    return {std::int16_t(RoundToInt(center.x-float(sizeX)*.5f)),
            std::int16_t(RoundToInt(center.z-float(sizeZ)*.5f))};
}

gpg::Rect2i SOCellPos::Bounds(SCoordsVec2 center,int sizeX,int sizeZ) {
    auto cell=FromCenter(center,sizeX,sizeZ);
    return {cell.x,cell.z,int(unsigned(cell.x)+unsigned(sizeX)),int(unsigned(cell.z)+unsigned(sizeZ))};
}

gpg::Vector3 SOCellPos::Center(const STIMap& map,int layers,int sizeX,int sizeZ) const {
    float cx=float(sizeX)*.5f+float(x),cz=float(z)+float(sizeZ)*.5f;
    return {cx,float(map.LayerHeight(cx,cz,layers)),cz};
}

bool SFootprint::SameBytes(const SFootprint& b) const {
    return !std::memcmp(this,&b,sizeof *this);
}

gpg::Rect2i SFootprint::Bounds(SOCellPos cell) const {
    return {cell.x,cell.z,cell.x+mSizeX,cell.z+mSizeZ};
}

gpg::Rect2i SFootprint::Bounds(SCoordsVec2 point) const {
    return SOCellPos::Bounds(point,mSizeX,mSizeZ);
}

gpg::Vector3 SFootprint::Center(const STIMap& map,SOCellPos pos) const {
    return pos.Center(map,mOccupancyCaps,mSizeX,mSizeZ);
}

gpg::Vector3 SFootprint::Position(const STIMap& map,SCoordsVec2 point) const {
    return {point.x,float(map.LayerHeight(point.x,point.z,mOccupancyCaps)),point.z};
}

gpg::Vector3 SFootprint::Snap(const STIMap& map,SCoordsVec2 point,int layers) const {
    if (!layers) layers=mOccupancyCaps;
    return SOCellPos::FromCenter(point,mSizeX,mSizeZ).Center(map,layers,mSizeX,mSizeZ);
}

} // namespace Moho
