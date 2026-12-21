#include "UnitMotion.h"
#include "LuaVectorMath.h"
#include "NavigationAgent.h"
#include "Projectile.h"
#include "SharedRandom.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitTerrain.h"
#include <algorithm>
#include <stdexcept>

namespace Moho {
namespace {
using Vec=gpg::Vector3;
constexpr float maximum=std::numeric_limits<float>::max();

void AddImpulse(SPhysBody& body,Vec impulse) {                               // 0x7b18b0
    Vec delta=body.mMass==0 ? Vec{maximum,maximum,maximum}:impulse*(1.f/body.mMass);
    body.mVelocity=body.mVelocity+delta;
}

bool WasMoving(const Unit& unit,const SPhysBody& body) {                      // 0x7b3d90
    if (auto* bp=unit.GetUnitBlueprint(); bp && bp->mAir.mCanFly)
        return draw::Length(body.mVelocity)>.001f;
    auto* agent=unit.mNavigationAgent;
    return agent && (agent->mUnknown28<=1 || agent->mUnknown28==4);
}

Vec Tumble(CMersenneTwister& rng,const SPhysBody& body) {
    auto random=[&](float inv) {
        float limit=std::min(inv*.2f,2.f);
        return RandomRange(rng,-limit,limit);
    };
    const Vec inv=body.mInverseInertia;
    // X and Y spill through float slots. Z stays in the x87 register
    // until the division by the third inverse inertia component.
    float x=float(random(inv.x)),y=float(random(inv.y));
    double z=random(inv.z);
    return body.mRotation.Rotate({x/inv.x,y/inv.y,float(z/inv.z)});
}
} // namespace

bool CUnitMotion::SupportsCurrentLayer() const {
    auto type=mUnit->mUnitVariable.mMovement;
    switch (mUnit->mVariable.mLayer) {
    case LAYER_Land:
        return type==RULEUMT_Land || type==RULEUMT_AmphibiousFloating ||
               type==RULEUMT_Amphibious || type==RULEUMT_Biped ||
               type==RULEUMT_Hover || type==RULEUMT_Jump;
    case LAYER_Seabed: return type==RULEUMT_Amphibious;
    case LAYER_Sub: return type==RULEUMT_SurfacingSub;
    case LAYER_Water:
        return type==RULEUMT_Water || type==RULEUMT_AmphibiousFloating ||
               type==RULEUMT_SurfacingSub || type==RULEUMT_Hover || type==RULEUMT_Jump;
    default: return true;
    }
}

void CUnitMotion::RecoilImpulse(Vec impulse) {
    auto forward=draw::RotateZ(mUnit->GetTransform().rotation);
    auto axial=Projectile::ProjectVelocity(forward,impulse);
    mRollVelocity+=(impulse-axial)*.1f;
}

void CUnitMotion::ApplyImpulse(Vec impulse,bool ballistic,float gravity) {
    if (mUnit->IsDead() || mUnit->IsBeingBuilt()) return;
    auto& body=mUnit->RequireBody();
    if (mUnit->mUnitVariable.mMovement==RULEUMT_Air) {
        AddImpulse(body,impulse);
        return;
    }

    if (WasMoving(*mUnit,body)) mUnknown8E=true;
    mVelocity=impulse+mVelocity*.5f;
    mPreviousVelocity=impulse+mPreviousVelocity*.5f;
    if (ballistic) {
        auto* random=mUnit->mSim->mRandom;
        if (!random) throw std::logic_error("ballistic impulse requires simulation random stream");
        body.SetTransform(mUnit->GetTransform());
        mAngularMomentum=Tumble(random->mTwister,body);
        ChangeUnitLayer(*mUnit,LAYER_Air);
        SetMotionState(MotionState::Ballistic);
        // Keep both rounds of scaling, including the zero mass behavior.
        AddImpulse(body,impulse*body.mMass);
        mBallisticImpulse=impulse+mBallisticImpulse;
        if (gravity!=maximum) mGravityOverride=gravity;
        mUnknown90=false;
    } else {
        float limit=mUnit->mGuardState->goalMargin*.2f;
        if (draw::Length(mVelocity)>limit) {
            draw::SetMagnitude(mVelocity,limit);
            mPreviousVelocity=mVelocity;
        }
        mUnknown90=true;
    }
    mUnknown8D=true;
}
} // namespace Moho