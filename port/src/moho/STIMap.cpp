#include "STIMap.h"
#include "BoundsReflect.h"
#include "Frustum.h"
#include "GeometreeCollision.h"
#include "HeightMap.h"
#include "SimulationEnums.h"
#include <cmath>
#include <limits>

namespace Moho {
using gpg::Vector3;
namespace {
constexpr float infinity=std::numeric_limits<float>::infinity();

Vector3 At(const draw::Ray& ray,float t) {
    return ray.origin+ray.direction*t;
}
}

bool HasCoordinates(Vector3 v) {
    return !std::isnan(v.x) && !std::isnan(v.y) && !std::isnan(v.z);
}

Vector3 IntersectPlane(const draw::Ray& ray,const gpg::Plane& plane,SurfaceContact* contact) {
    auto n=plane.normal,d=ray.direction,p=ray.origin;
    const float denominator=(d.y*n.y+d.z*n.z)+n.x*d.x;
    if (denominator!=0) {
        const float t=(plane.distance-((p.x*n.x+n.y*p.y)+n.z*p.z))/denominator;
        if (t>=ray.minimum && t<=ray.maximum) {
            if (contact) contact->time=t;
            return At(ray,t);
        }
    }
    return InvalidVector3f();
}

gpg::AxisAlignedBox STIMap::Bounds() const {
    auto box=Heights().Bounds(0,0,Heights().LevelCount());
    if (mWater && mWaterElevation>box.high.y) box.high.y=mWaterElevation;
    return box;
}

Vector3 STIMap::TraceTerrain(const draw::Ray& ray,SurfaceContact* contact) const {
    if (mWater && ray.minimum>-infinity) {
        const auto start=At(ray,ray.minimum);
        if (start.y<mWaterElevation) {
            // A submerged start updates the time only. Even the kind survives.
            if (contact) contact->time=ray.minimum;
            return start;
        }
    }
    const auto& heights=Heights();
    const float floor=mWater ? mWaterElevation : heights.Bounds(0,0,heights.LevelCount()).low.y;
    float time;
    const bool hit=heights.Trace(ray,time);
    if (hit && contact) contact->time=time;
    const auto point=hit ? At(ray,time) : InvalidVector3f();
    if (mWater ? point.y>=floor : HasCoordinates(point) && point.y>floor) {
        if (contact) contact->kind=SurfaceContact::Terrain;
        return point;
    }
    // The original marks the fallback even for a parallel or clipped ray.
    if (contact) contact->kind=SurfaceContact::Plane;
    return IntersectPlane(ray,{{0,1,0},floor},contact);
}

bool STIMap::TraceGeometry(const draw::Ray& ray,Vector3& hit) const {
    float distance;
    if (!mGeometry || !draw::IntersectLine(*mGeometry,ray.origin,ray.direction,distance)) return false;
    hit=At(ray,distance);
    return true;
}

Vector3 STIMap::TraceSurface(const draw::Ray& ray) const {
    Vector3 hit;
    return TraceGeometry(ray,hit) ? hit : TraceTerrain(ray);
}

Vector3 STIMap::TraceHighest(const draw::Ray& ray) const {
    Vector3 hit;
    const bool found=TraceGeometry(ray,hit);
    auto surface=TraceTerrain(ray);
    // The x86 local was uninitialized on a geometry miss.
    return found && hit.y>surface.y ? hit : surface;
}

float STIMap::TraceSurfaceAt(Vector3 pos) const {
    return TraceSurface({pos,{0,1,0},-infinity,infinity}).y;
}

float STIMap::HighestAt(Vector3 pos,float& terrain) const {
    terrain=float(TerrainHeight(pos.x,pos.z));
    float surface=TraceSurfaceAt(pos);
    return terrain>surface ? terrain : surface;
}

float STIMap::HighestAt(Vector3 pos) const {
    float terrain;
    return HighestAt(pos,terrain);
}

double STIMap::UnitHeight(int layers,Vector3 pos,float offset) const {
    if (layers&(LAYER_Land|LAYER_Seabed)) return TerrainHeight(pos.x,pos.z);
    if (layers&LAYER_Water) return WaterElevation();
    if (layers&LAYER_Sub) return double(offset)+WaterElevation();
    if (layers&LAYER_Air) return double(HighestAt(pos))+offset;
    return 0;
}
} // namespace Moho
