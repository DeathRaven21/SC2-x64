#include "STIMap.h"
#include "CommandLine.h"
#include "Frustum.h"
#include "GridLine.h"
#include "HeightMap.h"
#include "SimResources.h"
#include "UnitBlueprint.h"
#include <algorithm>
#include <climits>
#include <cmath>
#include <limits>

namespace Moho {
namespace {
constexpr float unit=1.f/128;
constexpr int ground=LAYER_Land|LAYER_Seabed;
constexpr int submerged=LAYER_Seabed|LAYER_Sub|LAYER_Water;

int Truncate(float x) {
    return x>=-0x1p31f && x<0x1p31f ? int(x):INT_MIN;
}
int CeilToInt(float x) {
    const int rounded=RoundToInt(x);
    return int(unsigned(rounded)+unsigned(x>std::nearbyint(x)));
}
gpg::Rect2i Enclosing(gpg::Rect2f r) {
    return {FloorToInt(r.x0),FloorToInt(r.y0),CeilToInt(r.x1),CeilToInt(r.y1)};
}
} // namespace

float STIMap::TerrainSample(int x,int z) const {
    const auto& h=Heights();
    x=std::clamp(x,0,Width());
    z=std::clamp(z,0,Height());
    return h.Data()[std::size_t(z)*h.Width()+x]*unit;
}

int STIMap::FootprintLayers(SOCellPos cell,const SFootprint& fp) const {
    const auto r=fp.Bounds(cell);
    // The inclusive footprint also checks the blocking flag at its far
    // corner, so an endpoint on the outer sample border is rejected.
    if (r.x0<0 || r.y0<0 || r.x1>=Width() || r.y1>=Height()) return 0;
    const auto& h=Heights();
    const auto stride=h.Width();
    auto at=[&](int x,int z){ return int(h.Data()[std::size_t(z)*stride+x]); };
    int low=65535,high=0;
    for (int z=r.y0;z<=r.y1;++z) {
        for (int x=r.x0;x<=r.x1;++x) {
            if (IsBlocking(x,z)) return 0;
            const int y=at(x,z);
            low=std::min(low,y);
            high=std::max(high,y);
        }
    }
    int layers=fp.mOccupancyCaps;
    const auto water=WaterElevation();
    // The first comparison retains the x87 difference in a register.
    if (fp.mMinWaterDepth>double(water)-high*unit) layers&=~submerged;
    if (water-low*unit>fp.mMaxWaterDepth) layers&=~ground;
    if ((layers&ground) && fp.mMaxSlope!=0) {
        int slope=0;
        for (int z=r.y0;z<=r.y1;++z)
            for (int x=r.x0;x<=r.x1;++x) {
                if (x>r.x0) slope=std::max(slope,std::abs(at(x,z)-at(x-1,z)));
                if (z>r.y0) slope=std::max(slope,std::abs(at(x,z)-at(x,z-1)));
            }
        if (slope*unit>fp.mMaxSlope) layers&=~ground;
    }
    return layers;
}

int STIMap::CellLayers(SOCellPos cell,const SFootprint& fp) const {
    // This variant checks only one blocking cell and its four height samples.
    if (IsBlocking(cell.x,cell.z)) return 0;
    const auto& h=Heights();
    const auto* p=h.Data()+std::size_t(cell.z)*h.Width()+cell.x;
    const int a=p[0],b=p[1],c=p[h.Width()],d=p[h.Width()+1];
    int layers=fp.mOccupancyCaps;
    const auto water=WaterElevation();
    if (fp.mMinWaterDepth>water-std::max({a,b,c,d})*unit) layers&=~submerged;
    if (water-std::min({a,b,c,d})*unit>fp.mMaxWaterDepth) layers&=~ground;
    if ((layers&ground) && fp.mMaxSlope!=0) {
        const int slope=std::max({std::abs(a-b),std::abs(c-d),std::abs(a-c),std::abs(b-d)});
        if (slope*unit>fp.mMaxSlope) layers&=~ground;
    }
    return layers;
}

bool STIMap::CheckSkirtEdges(const RUnitBlueprint& bp,gpg::Rect2f r,float& low,float& high) const {
    int left=int(unsigned(Truncate(r.x0))-1),right=int(unsigned(Truncate(r.x1))+1);
    int top=Truncate(r.y0),bottom=Truncate(r.y1);
    const int above=int(unsigned(top)-1),below=int(unsigned(bottom)+1);
    low=std::numeric_limits<float>::max();
    high=-low;
    auto include=[&](int x,int z) {
        const float y=TerrainSample(x,z);
        low=std::min(low,y);
        high=std::max(high,y);
    };
    // Repeated clamped samples outside the map have the same extrema.
    if (left<=right)
        for (int x=std::clamp(left,0,Width());x<=std::clamp(right,0,Width());++x) {
            include(x,above);
            include(x,below);
        }
    if (top<=bottom)
        for (int z=std::clamp(top,0,Height());z<=std::clamp(bottom,0,Height());++z) {
            include(left,z);
            include(right,z);
        }
    const float level=std::ceil(low);
    return bp.mPhysics.mMaxGroundVariation>=std::max(high-level,level-low);
}

bool STIMap::CheckSkirt(const RUnitBlueprint& bp,gpg::Rect2f r,float& low,float& high) const {
    const int left=std::clamp(Truncate(r.x0),0,Width()),right=std::clamp(Truncate(r.x1),0,Width());
    const int top=std::clamp(Truncate(r.y0),0,Height()),bottom=std::clamp(Truncate(r.y1),0,Height());
    int minimum=65535,maximum=0;
    const auto& h=Heights();
    for (int x=left;x<=right;++x)
        for (int z=top;z<=bottom;++z) {
            const int y=h.Data()[std::size_t(z)*h.Width()+x];
            minimum=std::min(minimum,y);
            maximum=std::max(maximum,y);
        }
    low=minimum*unit;
    high=maximum*unit;
    return bp.mPhysics.mMaxGroundVariation>=high-low;
}

bool STIMap::CanBuild(const RUnitBlueprint& bp,const SFootprint& fp,SCoordsVec2 point,
                      const IResources& resources,BuildSite& out,bool allowWater,
                      const CommandLine* options,const gpg::Rect2f* resourceArea) const {
    if (bp.Query10()) {
        const auto cell=SOCellPos::FromCenter(point,fp.mSizeX,fp.mSizeZ);
        out.layers=FootprintLayers(cell,fp);
        out.position=fp.Snap(*this,point,out.layers);
        return out.layers!=0;
    }

    out.layers=0;
    const auto& footprint=bp.mFootprint;
    const auto cell=SOCellPos::FromCenter(point,footprint.mSizeX,footprint.mSizeZ);
    out.position=footprint.Center(*this,cell);
    const auto skirt=bp.SkirtBounds(point);
    const auto bounds=Enclosing(skirt);
    if (bounds.x0<0 || bounds.y0<0 || bounds.x1>Width() || bounds.y1>Height()) return false;
    int layers=bp.mPhysics.mBuildOnLayerCaps;
    if (allowWater) layers|=LAYER_Water;
    float low,high;
    if (!CheckSkirt(bp,skirt,low,high)) layers&=~ground;
    const auto water=WaterElevation();
    if (water>low) layers&=~LAYER_Land;
    if (high>water-footprint.mMinWaterDepth) layers&=~submerged;
    if (!layers) return false;
    // The caller can inspect the surviving terrain layers even when the
    // resource restriction below rejects the site.
    out.layers=layers;
    switch (bp.mPhysics.mBuildRestriction) {
    case RULEUBR_None:
        return !resources.Overlaps(RESTYPE_Mass,resourceArea ? *resourceArea : skirt);
    case RULEUBR_OnMassDeposit:
        if (options && options->Find("/nomass")) return true;
        return resources.Fits(RESTYPE_Mass,resourceArea ? Enclosing(*resourceArea) : bp.FootprintBounds(point));
    case RULEUBR_OnHydrocarbonDeposit:
        return resources.Fits(RESTYPE_Hydrocarbon,resourceArea ? Enclosing(*resourceArea) : bp.FootprintBounds(point));
    default:
        return true;
    }
}

gpg::Vector3 STIMap::TraceHeightField(const draw::Ray& ray,SurfaceContact* contact) const {
    draw::Point2 times{};
    auto hit=Heights().Intersect(ray,contact ? &times:nullptr);
    if (contact && HasCoordinates(hit)) {
        contact->time=times.x;
        contact->kind=SurfaceContact::Terrain;
    }
    return hit;
}
} // namespace Moho
