#include "DrawCull.h"
#include "BoundsReflect.h"
#include "../gpg/FloatMath.h"
#include <limits>
#include <utility>

namespace Moho::draw {
namespace {
using gpg::Vector3;
using gpg::Vector4;
using gpg::AxisAlignedBox;
using gpg::Sphere;

float Evaluate(const Vector4& equation,Vector3 v) {
    // The SHUFPS reduction sums Y and W, then X and Z, before combining.
    return (equation.y*v.y+equation.w)+(equation.x*v.x+equation.z*v.z);
}

float CornerDistance(const Vector4& equation,const Vector4& mask,const AxisAlignedBox& box) {
    return Evaluate(equation,{std::signbit(mask.x) ? box.high.x : box.low.x,
                              std::signbit(mask.y) ? box.high.y : box.low.y,
                              std::signbit(mask.z) ? box.high.z : box.low.z});
}

bool Intersect(const Frustum& f,const Ray& r,bool forward,bool testOnly,Point2& times) {
    constexpr float epsilon=1.e-6f;
    float low=-std::numeric_limits<float>::infinity();
    float high=std::numeric_limits<float>::infinity();
    bool entered=false;
    for (size_t i=0;i<f.planes.size();++i) {
        const auto& plane=f.planes[i];
        const float origin=plane.normal.Dot(r.origin)-plane.distance;
        const float direction=plane.normal.Dot(r.direction);
        if (std::fabs(direction)<epsilon) {
            if (origin>epsilon) return false;
            // Both boolean shortcuts return at the first parallel plane,
            // while the variants producing a point continue clipping.
            if (testOnly) return true;
            continue;
        }
        float t=-(origin/direction);
        if (direction>0.f) {
            if (forward && t<0.f) return false;
            if (t<high) high=t;
        } else {
            if (t>low) low=t;
            if (t>=0.f) entered=true;
        }
        if (low>high) return false;
    }
    if (testOnly) return !forward || low>0.f || !entered;
    if (forward ? low<0.f : std::fabs(low)>std::fabs(high)) std::swap(low,high);
    times={low,high};
    return true;
}

Vector3 Point(const Frustum& f,const Ray& ray,bool forward,Point2* out) {
    Point2 times;
    if (!Intersect(f,ray,forward,false,times)) return InvalidVector3f();
    if (out) *out=times;
    return ray.origin+ray.direction*times.x;
}

} // namespace

bool Visible(const Frustum& f,const Box3f& box) {
    Frustum local;
    local.planes.resize(f.planes.size(),{});
    const auto& x=box.axis[0];
    const auto& y=box.axis[1];
    const auto& z=box.axis[2];
    auto localX=[&](Vector3 v) { return v.y*x.y+v.z*x.z+v.x*x.x; };
    for (size_t i=0;i<f.planes.size();++i) {
        auto n=f.planes[i].normal;
        local.planes[i]={{localX(n),n.Dot(y),n.z*z.z+n.x*z.x+n.y*z.y},
                         gpg::LoadX87(f.planes[i].distance)};
    }
    local.Rebuild();
    Vector3 center{localX(box.center),box.center.Dot(y),box.center.Dot(z)};
    return Visible(local,AxisAlignedBox{center-box.extent,box.extent+center});
}

bool Visible(const Frustum& f,const Sphere& s) {
    for (size_t i=0;i<f.planes.size();++i)
        if (s.radius<Evaluate(f.equations[i],s.center)) return false;
    return true;
}

bool Visible(const Frustum& f,const Sphere& s,Vector3 motion) {
    const Vector3 end=s.center+motion;
    for (size_t i=0;i<f.planes.size();++i) {
        const auto& p=f.planes[i];
        float b=p.normal.Dot(end)-p.distance;
        if (!(b>0.f)) continue;
        auto n=p.normal,v=s.center;
        float a=n.z*v.z+n.y*v.y+n.x*v.x-p.distance;
        if (a>0.f && (a>=b ? b : a)>=s.radius) return false;
    }
    return true;
}

bool Visible(const Frustum& f,const AxisAlignedBox& box) {
    for (size_t i=0;i<f.planes.size();++i)
        if (!(CornerDistance(f.equations[i],f.negative[i],box)<0.f)) return false;
    return true;
}

bool Cull(const Frustum& f,const AxisAlignedBox& box,uint32_t& activePlanes) {
    uint32_t bit=1;
    for (size_t i=0;i<f.planes.size() && bit;++i,bit<<=1) {
        if (!(activePlanes&bit)) continue;
        const auto& equation=f.equations[i];
        if (!(CornerDistance(equation,f.negative[i],box)<0.f)) return false;
        if (CornerDistance(equation,f.positive[i],box)<=0.f) activePlanes&=~bit;
    }
    return true;
}

bool Visible(const Frustum& f,const AxisAlignedBox& box,uint32_t activePlanes) {
    uint32_t bit=1;
    for (size_t i=0;i<f.planes.size() && bit;++i,bit<<=1)
        if ((activePlanes&bit) && !(CornerDistance(f.equations[i],f.negative[i],box)<0.f))
            return false;
    return true;
}

Vector3 IntersectLine(const Frustum& f,const Ray& r,Point2* out) { return Point(f,r,false,out); }
Vector3 IntersectRay(const Frustum& f,const Ray& r,Point2* out) { return Point(f,r,true,out); }
bool IntersectsLine(const Frustum& f,const Ray& r) {
    Point2 ignored;
    return Intersect(f,r,false,true,ignored);
}
bool IntersectsRay(const Frustum& f,const Ray& r) {
    Point2 ignored;
    return Intersect(f,r,true,true,ignored);
}

bool ClipRay(Ray& r,const AxisAlignedBox& box) {
    for (int i=0;i<3;++i) {
        const float d=r.direction[i];
        if (!(std::fabs(d)>=std::numeric_limits<float>::min())) continue;
        const float inv=1.f/d;
        const float a=(box.low[i]-r.origin[i])*inv;
        const float b=(box.high[i]-r.origin[i])*inv;
        const float near=d>0.f ? a : b,far=d>0.f ? b : a;
        if (near>r.minimum) r.minimum=near;
        r.maximum=far>r.maximum ? r.maximum : far;
    }
    return r.maximum>=r.minimum;
}

} // namespace Moho::draw
