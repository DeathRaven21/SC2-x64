#include "PhysBody.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "Sim.h"
#include "DrawBounds.h"
#include "LuaVectorMath.h"
#include "../gpg/FloatMath.h"
#include <stdexcept>

namespace Moho {
using gpg::LoadX87;

SPhysBody::SPhysBody(SPhysConstants* constants,const PhysBodyParameters& p)
    : mConstants(constants) {
    SetParameters(p);
}

void SPhysBody::SetParameters(const PhysBodyParameters& p) {
    mMass=LoadX87(p.mMass);
    mFallingMass=LoadX87(p.mFallingMass);
    mVolume=LoadX87(p.mVolume);
    mDragArea=LoadX87(p.mDragArea);
    mInverseInertia={1.f/(p.mMass*p.mInertia.x),1.f/(p.mMass*p.mInertia.y),
                     1.f/(p.mMass*p.mInertia.z)};
    mOffset={LoadX87(p.mOffset.x),LoadX87(p.mOffset.y),LoadX87(p.mOffset.z)};
}

SPhysBody& Unit::RequireBody() {
    if (mBody) return *mBody;
    PhysBodyParameters p;
    if (auto* bp=GetUnitBlueprint()) {
        float x=bp->mSizeX,y=bp->mSizeY,z=bp->mSizeZ;
        p.mMass=bp->mAverageDensity*x*z*y;
        p.mFallingMass=bp->mFallingDensity*x*z*y;
        p.mVolume=x*z*y;
        p.mDragArea=x*z*.65f;
        p.mInertia={bp->mInertiaTensorX,bp->mInertiaTensorY,bp->mInertiaTensorZ};
        p.mOffset={bp->mCollisionOffsetX,bp->mCollisionOffsetY+y*.5f,bp->mCollisionOffsetZ};
    }
    mBody=std::make_unique<SPhysBody>(mSim->mPhysConstants.get(),p);
    mBody->SetTransform(GetTransform());
    return *mBody;
}

void SPhysBody::SetTransform(const VTransform& transform) {
    mRotation=draw::Rotation::Load(transform.rotation);
    mPosition=transform.rotation.Rotate(mOffset)+transform.position;
}

VTransform SPhysBody::GetTransform() const {
    return {draw::Rotation::Load(mRotation),mPosition-mRotation.Rotate(mOffset)};
}

gpg::Vector3 SPhysBody::AngularVelocity() const {
    auto axes=draw::RotationAxes(mRotation);
    auto& rows=axes.row;
    auto v=mAngularMomentum;
    // The three dot products use different summation orders in 0x7867d0.
    float x=mInverseInertia.x*(v.x*rows[0].x+v.y*rows[0].y+v.z*rows[0].z);
    float y=mInverseInertia.y*(v.z*rows[1].z+v.y*rows[1].y+v.x*rows[1].x);
    float z=mInverseInertia.z*(v.z*rows[2].z+v.y*rows[2].y+v.x*rows[2].x);
    return rows[2]*z+rows[1]*y+rows[0]*x;
}

gpg::Vector3 PredictPosition(const Unit* unit,float seconds) {
    if (!unit) return {};
    auto position=unit->GetPosition();
    if (!unit->mUnitMotion || !unit->mBody) return position;
    auto turn=unit->mBody->AngularVelocity();
    auto velocity=unit->GetVelocity();
    auto rotation=draw::AxisAngle({0,1,0},turn.y*.1f);
    // At 2^25 ticks single-precision subtraction of one cannot advance.
    // This also prevents an infinite loop on positive infinity.
    for (float time=seconds*10.f;time>0;time-=1.f) {
        if (time-1.f==time) throw std::out_of_range("prediction step cannot advance");
        velocity=rotation.Rotate(velocity);
        if (time<=1.f) {
            position.x+=velocity.x*time;
            position.z+=velocity.z*time;
        } else {
            position.x+=velocity.x;
            position.z+=velocity.z;
        }
    }
    return position;
}
} // namespace Moho
