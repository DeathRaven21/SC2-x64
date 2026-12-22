#include "CameraImpl.h"
#include "Orientation.h"
#include "STIMap.h"
#include "UserWorldView.h"
#include <algorithm>
#include <limits>

namespace Moho {
void CameraImpl::CenterCursor() {
    if (!tracking.terrain || !input.cursor) return;
    draw::Point2 origin,size;
    GetViewport(origin,size);
    draw::Point2 center{size.x*.5f+origin.x,size.y*.5f+origin.y};
    const auto& map=*tracking.terrain;
    auto hit=map.TraceSurface(mOther.ScreenRay(center));
    if (!HasCoordinates(hit)) return;
    hit.y=map.SurfaceHeight(hit.x,hit.z);
    auto updated=*input.cursor;
    focus=goal=updated.position=hit;
    updated.feedback.x=center.x;
    updated.feedback.y=center.y;
    *input.cursor=updated;
}

gpg::Vector3 CameraImpl::SnapLine(gpg::Vector3 point,const draw::Camera& camera) const {
    if (tracking.name!="WorldCamera" || !tracking.terrain) return point;
    const auto& map=*tracking.terrain;
    WorldCursor cursor;
    if (input.cursor) cursor=*input.cursor;
    auto area=(!input.cursor || defeated)?gpg::Rect2i{0,0,mapWidth,mapHeight}:playable;
    const float centerX=float(area.x1+area.x0)*.5f,centerZ=float(area.y1+area.y0)*.5f;
    constexpr float infinity=std::numeric_limits<float>::infinity();
    const auto surface=map.TraceSurface({focus,draw::Direction(yaw,pitch),-infinity,infinity});
    float height=cursor.position.y;
    if (HasCoordinates(surface) && (controls.fixedDistance || surface.y>height)) height=surface.y;
    auto bounds=map.Bounds();
    float middle=(bounds.low.y+bounds.high.y)*.5f;
    float limit=MaxDistance(!input.cursor);
    float fraction=std::max(0.f,std::min(limit,distance))/limit;
    height=fraction*(middle-height)+height;

    auto hit=map.TraceSurface(camera.ScreenRay(pointer));
    if (!HasCoordinates(hit)) return point;
    float dx=centerX-cursor.position.x,dz=centerZ-cursor.position.z;
    float squared=dz*dz+dx*dx;
    if (!(squared>0)) return point;
    float along=((hit.x-cursor.position.x)*dx+(hit.z-cursor.position.z)*dz)/squared;
    gpg::Vector3 target{along*dx+cursor.position.x,height,along*dz+cursor.position.z};
    float weight=std::clamp(distance,0.f,60.f)*(1.f/60);
    return point+(target-point)*weight;
}
} // namespace Moho