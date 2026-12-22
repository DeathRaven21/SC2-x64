#include "RayBox2.h"
#include "../gpg/FloatMath.h"
#include <cmath>
#include <limits>

namespace Moho::draw {
namespace {
Point2 Copy(Point2 v) { return {gpg::LoadX87(v.x),gpg::LoadX87(v.y)}; }
Point2 Along(const Ray2f& ray,float t) {
    Point2 delta{t*ray.direction.x,t*ray.direction.y};                         // 0xdabae0
    return {ray.origin.x+delta.x,ray.origin.y+delta.y};
}
}

Box2f MakeBox2(Point2 center,Point2 axis0,Point2 axis1,float x,float y) {
    return {Copy(center),{Copy(axis0),Copy(axis1)},{x,y}};
}

Point2 Perpendicular(Point2 v) { return {gpg::LoadX87(v.y),-v.x}; }

bool IntrRay2Box2::Test() const {
    auto diff=mRay.origin-mBox.center;
    for (int i=0;i<2;++i) {
        float v=float(mRay.direction.Dot(mBox.axis[i]));
        float d=float(diff.Dot(mBox.axis[i]));
        if (std::fabs(d)>mBox.extent[i] && double(d)*v>=0) return false;
    }
    auto normal=Perpendicular(mRay.direction);
    float d=std::fabs(float(normal.Dot(diff)));
    float x=std::fabs(float(normal.Dot(mBox.axis[0])));
    float y=std::fabs(float(normal.Dot(mBox.axis[1])));
    float span=float(double(mBox.extent[0])*x+double(mBox.extent[1])*y);
    return span>=d;
}

bool IntrRay2Box2::Find() {
    return DoClipping(0.f,std::numeric_limits<float>::max(),mRay,mBox,true,
                      mQuantity,mPoints,mType);
}

bool IntrRay2Box2::Clip(float denom,float numer,float& start,float& end) {
    // The x87 comparison retains the product until the branch. Only the
    // parameter written back to the interval is rounded to single precision.
    if (denom>0) {
        if (numer>double(denom)*end) return false;
        if (numer>double(denom)*start) start=numer/denom;
    } else if (denom<0) {
        if (numer>double(denom)*start) return false;
        if (numer>double(denom)*end) end=numer/denom;
    } else return numer<=0;
    return true;
}

bool IntrRay2Box2::DoClipping(float start,float end,const Ray2f& ray,const Box2f& box,
                            bool solid,int& count,Point2* points,Type& type) {
    const float first=start,last=end;
    auto delta=ray.origin-box.center;
    for (int i=0;i<2;++i) {
        float d=float(delta.Dot(box.axis[i]));
        float v=float(ray.direction.Dot(box.axis[i]));
        if (!Clip(v,-d-box.extent[i],start,end) ||
            !Clip(-v,d-box.extent[i],start,end)) {
            type=Empty;
            count=0;
            return false;
        }
    }
    if (!solid && start==first && end==last) {
        type=Empty;
        count=0;
        return false;
    }
    points[0]=Along(ray,start);
    if (end>start) {
        points[1]=Along(ray,end);
        type=Segment;
        count=2;
    } else {
        type=Point;
        count=1;
    }
    return true;
}
} // namespace Moho::draw
