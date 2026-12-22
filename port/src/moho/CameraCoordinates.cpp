#include "CameraImpl.h"
#include "BoundsReflect.h"
#include "DrawMath.h"
#include "Orientation.h"
#include "STIMap.h"
#include "../gpg/FloatMath.h"
#include <cmath>
#include <cstring>
#include <limits>

namespace Moho {
gpg::Vector3 CameraImpl::ScreenToWorld(draw::Point2 p,bool includePlane) const {
    if (!tracking.terrain) return InvalidVector3f();
    const auto& map=*tracking.terrain;
    const auto ray=ScreenRay(p);
    auto hit=map.TraceTerrain(ray);
    if (includePlane) {
        auto high=IntersectPlane(ray,{{0,1,0},map.WaterParameters()[3]});
        if (high.y>hit.y) return high;
    }
    return hit;
}

void CameraImpl::SetAbsoluteCoords(bool absolute) {
    if (lockFocus==absolute) return;
    if (!absolute && tracking.terrain) {
        constexpr float infinity=std::numeric_limits<float>::infinity();
        const auto& map=*tracking.terrain;
        const draw::Ray ray{focus,draw::Direction(yaw,pitch),-infinity,infinity};
        auto hit=map.TraceSurface(ray);
        if (HasCoordinates(hit)) {
            const auto& eye=mCamera.inverseView.row[3];
            const float dx=eye[0]-hit.x,dy=eye[1]-hit.y,dz=eye[2]-hit.z;
            const auto range=draw::Sqrt(dz*dz+dy*dy+dx*dx);
            distance=targetDistance=float(2*std::tan(double(fov)*.5)*range);
            focus=hit;
        } else {
            const auto terrain=map.TraceTerrain(ray);
            distance=targetDistance=map.SurfaceHeight(terrain.x,terrain.z);
            const float range=float(distance/std::tan(double(fov)*.5)*.5);
            auto q=draw::Multiply(draw::Orientation(yaw,pitch),{0,0,1,0});
            const gpg::Vector3 axis{(q.x*q.z+q.y*q.w)*2,(q.y*q.z-q.x*q.w)*2,
                                    1-2*(q.y*q.y+q.x*q.x)};
            focus=focus-axis*range;
        }
    }
    goal=focus;
    lockFocus=absolute;
}

void CameraImpl::SetAccMode(const char* value) {
    if (!_stricmp(value,"Linear")) tracking.easing=0;
    else if (!_stricmp(value,"FastInSlowOut")) tracking.easing=1;
    else if (!_stricmp(value,"SlowInOut")) tracking.easing=2;
}

gpg::Vector3 CameraImpl::Target() const {
    return {gpg::LoadX87(goal.x),gpg::LoadX87(goal.y),gpg::LoadX87(goal.z)};
}

gpg::AxisAlignedBox CameraImpl::TargetBounds() const {
    const float half=targetDistance*.5f;
    return {{goal.x-half,goal.y,goal.z-half},{goal.x+half,goal.y,goal.z+half}};
}
} // namespace Moho
