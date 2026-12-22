#include "CameraImpl.h"
#include "AimMath.h"
#include "DrawBounds.h"
#include "Orientation.h"
#include "../gpg/FloatMath.h"
#include <cmath>

namespace Moho {
namespace {
constexpr float radians=.01745329238474369f;
constexpr float pi=3.1415927410125732f;
draw::Point2 Load(draw::Point2 v) { return {gpg::LoadX87(v.x),gpg::LoadX87(v.y)}; }
}

CameraImpl::CameraImpl(int w,int h) : playable{0,0,w,h},mapWidth(w),mapHeight(h) {}

void CameraImpl::SetViewport(draw::Point2 origin,draw::Point2 size) {
    mCamera.SetViewport(origin,size);
    aspect=size.x/size.y;
    SetPointer(origin.x+size.x*.5f,origin.y+size.y*.5f);
    mOther.SetViewport(origin,size);
}

void CameraImpl::GetViewport(draw::Point2& origin,draw::Point2& size) const {
    origin=Load(mCamera.origin);
    size=Load(mCamera.size);
}

draw::Point2 CameraImpl::Project(gpg::Vector3 p) const { return mCamera.Project(p); }
draw::Ray CameraImpl::ScreenRay(draw::Point2 p) const { return mCamera.ScreenRay(p); }

void CameraImpl::SetLOD(float value) {
    mCamera.SetLOD(value);
    mOther.SetLOD(value);
}

double CameraImpl::WorldWidth(gpg::Vector3 p) const {
    const auto& v=mCamera.scaled;
    return double(p.z)*v.z+double(p.y)*v.y+double(p.x)*v.x+v.w;
}

float CameraImpl::MaxDistance(bool full,bool ignoreLimit) const {
    bool whole=full || defeated;
    float w=float(whole?mapWidth:playable.x1-playable.x0);
    float h=float(whole?mapHeight:playable.y1-playable.y0);
    float limit=settings.farZoom;
    if (!ignoreLimit && limit>0) {
        if (!(limit>w)) w=limit;
        if (!(limit>h)) h=limit;
    }
    if (expanded) w=settings.extraWidth*w*settings.extraWidth;
    float vertical=aspect*h;
    return vertical>w?vertical:w;
}

void CameraImpl::SetPointer(float x,float y) { pointer=Load({x,y}); }

void CameraImpl::Zoom(float steps) {
    const double amount=double(settings.zoomAmount)*steps*-.6931471824645996f;
    // x87 splits the power into integer and fractional terms. Infinite wheel
    // steps make the subtraction unordered and the subsequent clamp takes high.
    float high=MaxDistance();
    float d=std::isfinite(amount)?float(std::exp(amount)*targetDistance):high;
    if (!(high>d)) d=high;
    float low=controller?settings.controllerNearZoom:settings.nearZoom;
    if (low>d) d=low;
    targetDistance=d;
    lastWheel=steps;
}

void CameraImpl::Adjust(float steps) {
    auto pose=mCamera.pose;
    pose.position.y+=steps;
    mCamera.SetPose(pose);
}

void CameraImpl::Translate(float x,float y) {
    auto pose=mCamera.pose;
    auto axes=draw::RotationAxes(pose.rotation);
    axes.row[0].y=axes.row[2].y=0;
    pose.position=pose.position-axes.row[2]*y-axes.row[0]*x;
    mCamera.SetPose(pose);
}

void CameraImpl::Pan(float dx,float dy) {
    auto pose=mCamera.pose;
    auto [w,x,y,z]=pose.rotation;
    double a=2*(double(x)*z+double(w)*y);
    double b=1-2*(double(x)*x+double(y)*y);
    float heading=float(std::atan2(a,b)-double(dx)*radians);
    double angle=draw::Pitch(pose.rotation)-double(dy)*radians;
    float clamped=angle<pi*.5f?float(angle):pi*.5f;
    if (clamped< -pi*.5f) clamped=-pi*.5f;
    pose.rotation=draw::Orientation(heading,clamped);
    mCamera.SetPose(pose);
}

void CameraImpl::Orbit(float dx,float dy) {
    float scale=settings.spinSpeed/mCamera.size.x*radians;
    SetYaw(draw::WrapAngle(double(yaw)-dx*scale));
    if (settings.spinPitch) {
        float next=pitch+dy*scale;
        constexpr float limit=1.5607963800430298f;
        if (!(limit>next)) next=limit;
        if (settings.minPitch>next) next=settings.minPitch;
        SetPitch(next);
    }
}

void CameraImpl::Reset() {
    if (!rotated) return;
    resetting=true;
    if (mode!=2) mode=0;
}
} // namespace Moho
