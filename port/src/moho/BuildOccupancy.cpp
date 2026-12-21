#include "BuildOccupancy.h"
#include "GridLine.h"
#include "STIMap.h"
#include <algorithm>

namespace Moho {
namespace {
constexpr int landOrSeabed=LAYER_Land|LAYER_Seabed;
}

bool BuildOccupancy::Occupied(const gpg::BitArray2D& bits,SOCellPos pos) {
    const auto x=unsigned(pos.x),z=unsigned(pos.z);
    if (x>=unsigned(bits.mWidth) || z>=unsigned(bits.mHeight)) return true;
    return (bits.mBits[bits.mStride*z+(x>>5)] & (1u<<(x&31)))!=0;
}

void BuildOccupancy::Fill(gpg::BitArray2D& bits,gpg::Rect2i area,bool occupied) {
    bits.FillRect(area.x0,area.y0,area.x1-area.x0,area.y1-area.y0,occupied);
}

bool BuildOccupancy::Any(const gpg::BitArray2D& bits,gpg::Rect2i area) {
    return bits.AnyInRect(area.x0,area.y0,area.x1-area.x0,area.y1-area.y0);
}

int BuildOccupancy::CellLayers(SOCellPos cell,const SFootprint& fp,int layers) const {
    if (layers==-1) layers=map.CellLayers(cell,fp);
    if (!(fp.mFlags&1) && (layers&landOrSeabed) && Occupied(ground,cell)) layers&=~landOrSeabed;
    if ((layers&LAYER_Water) && Occupied(water,cell)) layers&=~LAYER_Water;
    return layers;
}

int BuildOccupancy::Layers(SOCellPos cell,const SFootprint& fp,int layers) const {
    // A single cell uses a different boundary test from a rectangle.
    if (std::max(fp.mSizeX,fp.mSizeZ)==1) return CellLayers(cell,fp,layers);
    if (layers==-1) layers=map.FootprintLayers(cell,fp);
    const auto rect=fp.Bounds(cell);
    if (!(fp.mFlags&1) && (layers&landOrSeabed) && Any(ground,rect)) layers&=~landOrSeabed;
    if ((layers&LAYER_Water) && Any(water,rect)) layers&=~LAYER_Water;
    return layers;
}

int BuildOccupancy::CenterLayers(SCoordsVec2 center,const SFootprint& fp) const {
    return Layers(SOCellPos::FromCenter(center,fp.mSizeX,fp.mSizeZ),fp);
}

int BuildOccupancy::PathLayers(SOCellPos cell,const SFootprint& fp,int layer) const {
    int layers=map.FootprintLayers(cell,fp);
    if (layer==LAYER_Water) layers&=~LAYER_Sub;
    return Layers(cell,fp,layers);
}

bool BuildOccupancy::PathClear(SOCellPos start,SOCellPos end,SCoordsVec2 offset,
                               const SFootprint& fp,int layer) const {
    GridLine line(float(start.x)+offset.x,float(start.z)+offset.z,
                  float(end.x)+offset.x,float(end.z)+offset.z,1);
    int x=line.cellX,z=line.cellY;
    do {
        SOCellPos cell{std::int16_t(x^line.maskX),std::int16_t(z^line.maskY)};
        if (!PathLayers(cell,fp,layer)) return false;
        // The x86 traversal subtracts the final endpoint. Using the start
        // instead changes rounded cross products for 0.1 / 0.9 edge traces.
        // A tie advances Z, including a line of zero length.
        if ((float(z+1)-line.y1)*line.dx>(float(x+1)-line.x1)*line.dy) ++x;
        else ++z;
    } while (float(x)<=line.x1 && float(z)<=line.y1);
    return true;
}
} // namespace Moho
