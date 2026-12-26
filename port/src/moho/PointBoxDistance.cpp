#include "PointBoxDistance.h"
#include "SimPrecision.h"
#include "MinimumDistance.h"
#include "../gpg/FloatMath.h"
#include <limits>

namespace Moho::draw {

Distance3f::Distance3f() : mTime(std::numeric_limits<float>::max()) {
    SetDifferenceStep(.001f);
}
void Distance3f::SetDifferenceStep(float step) {
    mStep=step>0 ? step : .001f;
    mInvStep=float(.5/mStep);
}
float Distance3f::GetDerivative(float t,Vec v0,Vec v1) const {
    const float after=Get(t+mStep,v0,v1);
    const float before=Get(t-mStep,v0,v1);
    if (SimPrecision::Single()) return (after-before)*mInvStep;
    return float((double(after)-before)*mInvStep);
}
float Distance3f::GetDerivativeSquared(float t,Vec v0,Vec v1) const {
    const float distance=Get(t,v0,v1);
    return float(2.*distance*GetDerivative(t,v0,v1));
}
float Distance3f::Get(float first,float last,Vec v0,Vec v1) {
    return Minimum(first,last,v0,v1,false);
}
float Distance3f::GetSquared(float first,float last,Vec v0,Vec v1) {
    return Minimum(first,last,v0,v1,true);
}
float Distance3f::Minimum(float first,float last,Vec v0,Vec v1,bool squared) {
    return MinimumDistance(*this,mTime,first,last,v0,v1,squared);
}

Box3f LoadBox(gpg::Vector3 center,const gpg::Vector3 (&axes)[3],gpg::Vector3 extent) {
    using gpg::LoadX87;
    return LoadBox({center,{axes[0],axes[1],axes[2]},
                    {LoadX87(extent.x),LoadX87(extent.y),LoadX87(extent.z)}});
}

float DistVector3Box3::Get(float time,Vec v0,Vec v1) const {
    const auto point=v0*time+mPoint;
    const auto box=LoadBox(v1*time+mBox.center,mBox.axis,mBox.extent);
    return float(DistVector3Box3(point,box).Get());
}
float DistVector3Box3::GetSquared(float time,Vec v0,Vec v1) const {
    const auto point=v0*time+mPoint;
    const auto box=LoadBox(v1*time+mBox.center,mBox.axis,mBox.extent);
    return DistVector3Box3(point,box).GetSquared();
}
float DistVector3Box3::GetSquared() {
    const Vec diff=mPoint-mBox.center;
    float square=0;
    Vec closest{};
    for (int i=0;i<3;++i) {
        const float value=float(Dot(diff,mBox.axis[i]));
        const float e=mBox.extent[i];
        closest[i]=value;
        float delta;
        if (value< -e) {
            closest[i]=-e;
            delta=value+e;
        } else if (value>e) {
            closest[i]=e;
            delta=value-e;
        } else continue;
        square=SimPrecision::Single() ? delta*delta+square : float(double(delta)*delta+square);
    }
    mClosest[0]=mPoint;
    mClosest[1]=mBox.center;
    for (int i=0;i<3;++i) mClosest[1]=mBox.axis[i]*closest[i]+mClosest[1];
    return square;
}

bool Contains(const Box3f& box,gpg::Vector3 point) {
    const auto diff=point-box.center;
    for (int i=0;i<3;++i)
        if (box.extent[i]<std::fabs(float(Dot(diff,box.axis[i])))) return false; // 0x543cd0
    return true;
}

} // namespace Moho::draw
