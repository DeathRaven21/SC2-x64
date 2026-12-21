#include "UnitMotion.h"
#include "PhysBody.h"
#include "SharedRandom.h"
#include "Sim.h"
#include "SimConsole.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "../gpg/FloatMath.h"

namespace Moho {
std::unique_ptr<CUnitMotion> CUnitMotion::Create(Unit& unit) {
    auto motion=std::make_unique<CUnitMotion>(unit);
    auto p=unit.GetPosition();
    motion->mDestination={gpg::LoadX87(p.x),gpg::LoadX87(p.y),gpg::LoadX87(p.z)};
    const auto& q=unit.GetTransform().rotation;
    motion->mDirection={(q.w*q.y+q.z*q.x)*2.f,(q.z*q.y-q.w*q.x)*2.f,
                        1.f-(q.y*q.y+q.x*q.x)*2.f};
    motion->mSurfaceOffset=0;
    motion->mUnknown90=true;

    const auto& bp=*unit.GetUnitBlueprint();
    auto& body=unit.RequireBody();
    // Motion resets the mass even on an existing body. The multiply order
    // here differs from the initial entity physics parameters.
    body.mMass=bp.mAverageDensity*bp.mSizeZ*bp.mSizeY*bp.mSizeX;
    body.mInverseInertia={1.f/(bp.mInertiaTensorX*body.mMass),
                          1.f/(bp.mInertiaTensorY*body.mMass),
                          1.f/(bp.mInertiaTensorZ*body.mMass)};
    body.SetTransform(unit.GetTransform());
    motion->mFuelUseTime=bp.mPhysics.mFuelUseTime;
    if (motion->mFuelUseTime>0) unit.mUnitVariable.mUnknown2C[0]=1;
    motion->mTransitionEnd=VTransform::Load(unit.GetTransform());
    motion->mTransitionStart=VTransform::Load(motion->mTransitionEnd);
    motion->UpdateSurface(unit.GetPosition());
    if (unit.mVariable.mLayer==LAYER_Sub) {
        motion->mSurfaceOffset=gpg::LoadX87(unit.GetAttributes().mValues[1]);
        motion->SetVerticalMotion(VerticalMotion::Bottom);
    }
    if (unit.mUnknown9AF && !unit.HasCategory("POD")) {
        SIM_RegisterVariables();
        auto& var=dynamic_cast<TSimConVar<float>&>(*CSimConCommand::Find("RandomElevationOffset"));
        float range=var.Get(*unit.mSim);
        motion->mRandomElevationOffset=float(RandomRange(unit.mSim->mRandom->mTwister,-range,range));
    }
    return motion;
}
} // namespace Moho
