#include "CollisionPrimitive.h"
#include "SimPrecision.h"
#include "BoxContact.h"
#include "BoxSphere.h"
#include "PointBoxDistance.h"
#include "../gpg/FloatMath.h"
#include <limits>
#include <type_traits>

namespace Moho {
namespace {
using Vec=gpg::Vector3;
using Box=draw::Box3f;
using Sphere=gpg::Sphere;
constexpr float epsilon=1.e-6f;
constexpr float maxTime=std::numeric_limits<float>::infinity();                // 0x10677f0

Vec Load(Vec v) { return {gpg::LoadX87(v.x),gpg::LoadX87(v.y),gpg::LoadX87(v.z)}; }
Sphere Load(const Sphere& s) { return {Load(s.center),gpg::LoadX87(s.radius)}; } // 0x5316f0
Box Load(const Box& b) { return draw::LoadBox(b); }                            // 0x5314e0, 0x531530

bool Segment(const Sphere& s,Vec start,Vec end,CollisionHit& hit) {             // 0x52fec0
    Vec dir=end-start;
    const float length=float(draw::Sqrt(dir.z*dir.z+dir.x*dir.x+dir.y*dir.y));
    if (!(std::fabs(length)<epsilon)) dir*=1.f/length;
    const Vec offset=start-s.center;
    const float b=offset.z*dir.z+offset.x*dir.x+offset.y*dir.y;
    const float c=offset.DotReverse(offset)-s.radius*s.radius;
    if (c>epsilon && b>epsilon) return false;
    const float discriminant=b*b-c;
    if (discriminant< -epsilon) return false;
    // 0x52fec0 subtracts the x87 square root before storing the
    // contact parameter. This also sets a projectile's impact fraction.
    const double root=SimPrecision::Single() ? -b-std::sqrt(discriminant)
                                             : -b-draw::Sqrt(discriminant);
    const float t=float(root);
    if (root<0 || t>length) return false;
    hit.position=start+dir*t;
    // The original multiplies the first root by the segment length.
    hit.distance=t*length;
    return true;
}

bool Segment(const Box& b,Vec start,Vec end,CollisionHit& hit) {                // 0x5307c0
    const Vec p=start-b.center,q=end-b.center;
    float first=0,last=1;
    for (int i=0;i<3;++i) {
        const Vec axis=b.axis[i];
        const float origin=axis.y*p.y+axis.z*p.z+axis.x*p.x;
        const float dir=axis.DotReverse(q)-origin;
        const float e=b.extent[i];
        if (std::fabs(dir)<epsilon) {
            if (origin< -e || origin>e) return false;
            continue;
        }
        const float inv=1.f/dir;
        float a=(-e-origin)*inv,c=(e-origin)*inv;
        if (a>c) std::swap(a,c);
        if (a>first) first=a;
        if (!(c>last)) last=c;
        if (first>last) return false;
    }
    const Vec travel=(end-start)*first;
    hit.position=start+travel;
    hit.distance=float(draw::Sqrt(travel.DotReverse(travel)));
    return true;
}

bool Penetration(float squared,float radius,float& depth) {
    if (!(radius*radius>squared)) return false;
    depth=SimPrecision::Single() ? radius-std::sqrt(squared) : float(radius-draw::Sqrt(squared));
    return true;
}
} // namespace

gpg::AxisAlignedBox draw::Enclose(const Sphere& s) {
    const Vec r{s.radius,s.radius,s.radius};
    return {s.center-r,s.center+r};
}

template<class Shape>
CColPrimitive<Shape>::CColPrimitive(const Shape& shape,Vec offset)              // 0x531110, 0x531320
    : mShape(Load(shape)),mOffset(Load(offset)) {}

template<class Shape>
gpg::AxisAlignedBox CColPrimitive<Shape>::Bounds() const {                     // 0x531190, 0x531390
    return draw::Enclose(mShape);
}

template<class Shape>
const gpg::Sphere* CColPrimitive<Shape>::GetSphere() const {                   // 0x52fcf0, 0x5306a0
    if constexpr (std::is_same_v<Shape,Sphere>) return &mShape;
    return nullptr;
}

template<class Shape>
const draw::Box3f* CColPrimitive<Shape>::GetBox() const {                      // 0x52fd00, 0x5306b0
    if constexpr (std::is_same_v<Shape,Box>) return &mShape;
    return nullptr;
}

template<class Shape>
void CColPrimitive<Shape>::SetPose(const draw::Pose& pose) {                   // 0x530150, 0x530c10
    mShape.center=pose.position+pose.rotation.Rotate(mOffset);
    if constexpr (std::is_same_v<Shape,Box>) {
        auto axes=draw::RotationAxes(pose.rotation);
        for (int i=0;i<3;++i) mShape.axis[i]=axes.row[i];
    }
}

template<class Shape>
gpg::Vector3 CColPrimitive<Shape>::GetOffset() const { return Load(mOffset); }   // 0x531150, 0x531350

template<class Shape>
void CColPrimitive<Shape>::SetOffset(Vec v) { mOffset=Load(v); }               // 0x531170, 0x531370

template<class Shape>
bool CColPrimitive<Shape>::IntersectSegment(Vec start,Vec end,CollisionHit& hit) const {
    return Segment(mShape,start,end,hit);
}

template<class Shape>
bool CColPrimitive<Shape>::IntersectBox(const Box& b,float& depth) const {
    if constexpr (std::is_same_v<Shape,Box>) {                                 // 0x530770
        draw::BoxContact contact{};
        if (!draw::Contact(mShape,b,contact)) return false;
        depth=contact.depth;
    } else {                                                                   // 0x52fda0
        draw::IntrBox3Sphere3 query(b,mShape);
        if (!query.Test()) return false;
        if (query.Find(maxTime,{},{}))
            depth=float(mShape.radius-draw::Length(query.GetContactPoint()-mShape.center));
    }
    return true;
}

template<class Shape>
bool CColPrimitive<Shape>::IntersectSphere(const Sphere& s,float& depth) const {
    if constexpr (std::is_same_v<Shape,Box>) {                                 // 0x5306c0
        draw::DistVector3Box3 query(s.center,mShape);
        return Penetration(query.GetSquared(),s.radius,depth);
    } else {                                                                   // 0x52fd10
        const Vec d=s.center-mShape.center;
        return Penetration(d.Dot(d),s.radius+mShape.radius,depth);
    }
}

template<class Shape>
bool CColPrimitive<Shape>::Contains(Vec point) const {
    if constexpr (std::is_same_v<Shape,Box>)                                   // 0x530bf0
        return draw::Contains(mShape,point);
    else                                                                       // 0x5300f0
        return draw::DistanceSq(point,mShape.center)<mShape.radius*mShape.radius;
}

template class CColPrimitive<gpg::Sphere>;
template class CColPrimitive<draw::Box3f>;
} // namespace Moho
