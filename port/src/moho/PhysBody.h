#pragma once
#include "TransformReflect.h"
#include "PhysConstants.h"

namespace Moho {
class Unit;
struct GroundContact {
    gpg::Vector3 point;
    float height;
};

struct PhysBodyParameters {
    float mMass=1,mFallingMass=1,mVolume=1,mDragArea=1;
    gpg::Vector3 mInertia{1,1,1},mOffset{};
};

// The body borrows gravity and density values from the simulation.
struct SPhysBody {
    explicit SPhysBody(SPhysConstants*,const PhysBodyParameters&);              // 0x785b60
    void SetParameters(const PhysBodyParameters&);                             // 0x785c50
    void AdvanceLinear(float dt,gpg::Vector3 force);                           // 0x785db0
    void AdvanceAngular(float dt,gpg::Vector3 torque);                         // 0x785ec0
    void AdvanceFall(float dt,float density);                                  // 0x7860f0
    void AdvanceTumble(float dt,gpg::Vector3 momentum);                         // 0x786230
    void AdvanceBallistic(float dt,gpg::Vector3 momentum,float density);       // 0x7863b0
    void AdvanceForces(float dt,gpg::Vector3 force,gpg::Vector3 torque);       // 0x7863e0
    void Impulse(gpg::Vector3 impulse,gpg::Vector3 point);                     // 0x786500
    void LocalImpulse(gpg::Vector3 impulse,gpg::Vector3 point);                // 0x7865f0
    void ResolveGroundContacts(const GroundContact*,unsigned count);           // 0x786d30
    void SetTransform(const VTransform&);                                       // 0x785cd0
    VTransform GetTransform() const;                                           // 0x785d40
    gpg::Vector3 AngularVelocity() const;                                      // 0x7867d0

    SPhysConstants* mConstants;
    float mMass,mFallingMass,mVolume,mDragArea;
    gpg::Vector3 mInverseInertia{};                                            // +0x14
    gpg::Vector3 mOffset{},mPosition{};                                        // +0x20,+0x2c
    draw::Rotation mRotation{1,0,0,0};                                        // +0x38
    gpg::Vector3 mVelocity{},mAngularMomentum{};                               // +0x48,+0x54
};

draw::Rotation AngularStep(gpg::Vector3);                                      // 0x787e30
gpg::Vector3 PredictPosition(const Unit*,float seconds);                       // 0x7038f0
} // namespace Moho
