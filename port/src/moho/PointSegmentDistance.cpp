#include "PointSegmentDistance.h"

namespace Moho::draw {

float DistVector3Segment3::Get(float time,Vec v0,Vec v1) const {
    const Vec point=v0*time+mPoint;
    const auto segment=LoadSegment(v1*time+mSegment.center,mSegment.direction,mSegment.extent);
    return float(DistVector3Segment3(point,segment).Get());
}
float DistVector3Segment3::GetSquared(float time,Vec v0,Vec v1) const {
    const Vec point=v0*time+mPoint;
    const auto segment=LoadSegment(v1*time+mSegment.center,mSegment.direction,mSegment.extent);
    return DistVector3Segment3(point,segment).GetSquared();
}
float DistVector3Segment3::GetSquared() {
    const auto& s=mSegment;
    const float t=float(Dot(s.direction,mPoint-s.center));
    if (t<=-s.extent) mClosest[1]=s.center-s.direction*s.extent;
    else if (t>=s.extent) mClosest[1]=s.center+s.direction*s.extent;
    else mClosest[1]=s.center+s.direction*t;
    mClosest[0]=mPoint;
    return float(LengthSquared(mClosest[1]-mClosest[0]));
}

} // namespace Moho::draw
