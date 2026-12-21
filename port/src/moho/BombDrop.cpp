#include "PhysConstants.h"
#include "BoundsReflect.h"
#include "DrawMath.h"
#include "Unit.h"

namespace Moho {
namespace {
using Vec=gpg::Vector3;
float Dot(Vec p,Vec q) { return p.z*q.z+p.x*q.x+p.y*q.y; }
float Length(Vec v) { return float(draw::Sqrt(v.z*v.z+v.y*v.y+v.x*v.x)); }
} // namespace

Vec SPhysConstants::BombDropPoint(Vec position,Vec velocity,Vec target) const {
    float gravity=float(draw::Sqrt(mGravity.x*mGravity.x+mGravity.y*mGravity.y+
                                   mGravity.z*mGravity.z));
    Vec up{-mGravity.x,-mGravity.y,-mGravity.z};
    draw::Normalize(up);
    // Both projected lengths are unsigned. Only the height difference
    // contributes a sign to the discriminant.
    float speed=Length(up*Dot(velocity,up));
    auto height=up*Dot(position-target,up);
    float sign=Dot(height,up)<0.f ? -2.f : 2.f;
    float discriminant=sign*Length(height)*gravity+speed*speed;
    if (discriminant<0.f) return InvalidVector3f();
    float root=float(draw::Sqrt(discriminant));
    float inverse=1.f/gravity;
    float time=-((root-speed)*inverse);
    if (!(time>=0.f)) {
        time=-((-speed-root)*inverse);
        if (!(time>=0.f)) return InvalidVector3f();
    }
    return target-(mGravity*.5f*time*time+velocity*time);
}

Vec BombDropPoint(const Unit& unit,Vec target) {
    return unit.mSim->mPhysConstants->BombDropPoint(unit.GetPosition(),unit.GetVelocity()*10.f,target);
}
} // namespace Moho
