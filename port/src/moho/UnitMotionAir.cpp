#include "UnitMotion.h"
#include "AiTransport.h"
#include "AiAttacker.h"
#include "SharedRandom.h"
#include "STIMap.h"
#include "UnitWeapon.h"
#include "DrawMath.h"
#include "LuaVectorMath.h"
#include "NavigationAgent.h"
#include "RotationMath.h"
#include "PhysBody.h"
#include "Projectile.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "../gpg/FloatMath.h"

namespace Moho {
using Vec=gpg::Vector3;

bool CUnitMotion::TransportHover() const {
    if (!(mUnit->GetUnitBlueprint()->mAir.mTransportHoverHeight>0)) return false;
    if (mUnit->HasState(UNITSTATE_TransportLoading)) return true;
    auto* transport=mUnit->mTransport;
    return transport && transport->GetCargo(false).mMembers.size()!=0;
}

bool CUnitMotion::LandingMode() const {
    return mTargetAltitude==0 || mUnknown5C!=std::numeric_limits<float>::infinity() ||
           TransportHover();
}

float CUnitMotion::FlightElevation() const {
    if (mCarrierApproach==2) {
        if (mUnknown5C!=std::numeric_limits<float>::infinity()) return mUnknown5C-mSurface;
        return mUnit->GetAttributes().mValues[1]*.25f;
    }
    return mUnit->GetAttributes().mValues[1]+mRandomElevationOffset;
}

float CUnitMotion::FlightLift(float limit,float scale) const {
    float lift=(scale-.5f)*mUnit->GetUnitBlueprint()->mAir.mLiftFactor;
    if (lift>0) return limit>lift ? lift:limit;
    float half=FlightElevation()*.5f;
    return half>mVerticalOffset ? half-mVerticalOffset:lift;
}

float CUnitMotion::FlightMoveGain(Vec velocity) const {
    if (mUnit->HasCategory("TARGETCHASER")) return 1.f;
    const auto& air=mUnit->GetUnitBlueprint()->mAir;
    float speed=float(draw::Sqrt(velocity.x*velocity.x+velocity.y*velocity.y+
                                 velocity.z*velocity.z));
    // The speed cap is the unit's current adjusted speed at +0x8a0.
    // KMove supplies the unmodified gain when the cap is reached.
    float cap=mUnit->mGuardState->goalMargin;
    if (speed>cap) speed=cap;
    if (!(speed>1)) speed=1;
    if (!(cap>speed)) return air.mKMove;
    float value=cap/speed;
    return value>air.mKMoveDamping ? air.mKMoveDamping:value;
}

void CUnitMotion::BankAircraft(const SPhysBody& body,Vec direction,FlightSteering& out) const {
    auto& bp=*mUnit->GetUnitBlueprint();
    auto change=body.mVelocity-mPriorAirVelocity;
    if (!bp.mAir.mBankForward)
        change=change-Projectile::ProjectVelocity(draw::RotateZ(body.mRotation),change);
    float factor=mVerticalOffset/bp.mPhysics.mElevation;
    if (factor>1) factor=1;
    float bank=bp.mAir.mBankFactor*factor;
    out.up=change*bank-mUnit->mSim->mPhysConstants->mGravity*.1f;
    out.forward={gpg::LoadX87(direction.x),gpg::LoadX87(direction.y),gpg::LoadX87(direction.z)};
}

namespace {
// The original constructs this rotation once at 0x107a830.
const draw::Rotation& QuarterTurn() {
    static const auto q=draw::RotationY(draw::HalfPi);
    return q;
}
float DotXZY(Vec a,Vec b) { return a.x*b.x+a.z*b.z+a.y*b.y; }
Vec UnitXZY(Vec a) {
    double length=draw::Sqrt(DotXZY(a,a));
    return length>0 ? a*(1.f/float(length)):Vec{};
}
} // namespace

void CUnitMotion::SteerWinged(Vec forward,Vec difference,Vec direction,Vec arrival,
                              FlightSteering& out,Vec& velocity,float& turn) const {
    const auto& bp=*mUnit->GetUnitBlueprint();
    const auto& air=bp.mAir;
    auto& rot=mUnit->GetTransform().rotation;
    float up=1.f-(rot.z*rot.z+rot.x*rot.x)*2.f;
    auto right=QuarterTurn().Rotate(forward);
    float speed=float(draw::Sqrt(difference.x*difference.x+difference.z*difference.z));
    float cap=mUnit->mGuardState->goalMargin;
    if (speed>cap) speed=cap;
    bool close=air.mStartTurnDistance>speed;
    if (close && mFlightMode==0) {
        direction=arrival;
    } else {
        velocity=forward*speed;
        if (mFlightMode==0 || mFlightMode==1 || mFlightMode==2) {
            float alignment=DotXZY(direction,forward);
            if (!(alignment>.5f)) alignment=.5f;
            if (close && mUnit->HasState(UNITSTATE_Guarding)) {
                float slow=speed/air.mStartTurnDistance;
                if (!(slow>.5f)) slow=.5f;
                if (!(slow>alignment)) alignment=slow;
            }
            velocity*=alignment;
        }
        velocity.y=FlightLift(difference.y,up);
    }
    if (!mUnit->HasState(UNITSTATE_MakingAttackRun) && mUnit->mNavigationAgent) {
        auto delta=mUnit->mNavigationAgent->mDisplacement;
        if (delta.x!=0 || delta.z!=0) {
            direction.x+=delta.x;
            direction.z+=delta.z;
            draw::Normalize(direction);
        }
    }
    auto horizontal=UnitXZY({direction.x,0,direction.z});
    float sign=DotXZY(right,direction)<0 ? -1.f:1.f;
    double yaw=draw::Atan2(horizontal.x,horizontal.z)-draw::Atan2(forward.x,forward.z);
    constexpr float pi=3.14159265358979323846f;
    float angle=float(yaw);
    if (yaw>pi) angle-=2*pi;
    else if (angle< -pi) angle+=2*pi;
    float limit=(mFlightMode==3 ? air.mCombatTurnSpeed:air.mTurnSpeed)*.1f;
    if (angle>limit) angle=limit;
    if (angle< -limit) angle=-limit;
    float half=float(double(angle)*5.);
    float sn=float(draw::Sine(half));
    draw::Rotation rotation{float(draw::Cosine(half)),sn*0.f,sn,sn*0.f};
    auto rotated=rotation.Rotate(forward);
    direction.x=rotated.x;direction.z=rotated.z;
    draw::Normalize(direction);

    float ratio=speed/air.mStartTurnDistance;
    float maximum=close ? .5f:1.f;
    if (ratio>maximum) ratio=maximum;
    float alignment=DotXZY(horizontal,forward);
    float bank=air.mBankFactor;
    if (mFlightMode==2) {
        bank*=10.f;
        alignment*=alignment;
        alignment*=alignment;
        alignment*=alignment;
    }
    float error=1.f-(alignment>0 ? alignment:0.f);
    float descent=mUnit->HasState(UNITSTATE_MovingDown) ?
                   mVerticalOffset/bp.mPhysics.mElevation:1.f;
    float weight=descent*error*bank*ratio*sign;
    auto pitch=horizontal*(((direction.x+direction.z)*0.f+direction.y)*ratio);
    auto axis=QuarterTurn().Rotate(direction);
    out.up=UnitXZY({axis.x*weight-pitch.x,axis.y*weight+1.f-pitch.y,axis.z*weight-pitch.z});
    out.forward=direction;
    if (mFlightMode==3) turn+=air.mTightTurnMultiplier*error;
    else if (mFlightMode==1 || mFlightMode==2) turn+=error;
}

void CUnitMotion::CircleTarget(const SPhysBody& body,FlightSteering& out,Vec& velocity,
                               const SCommandTarget& target) {
    auto& sim=*mUnit->mSim;
    const auto& bp=*mUnit->GetUnitBlueprint();
    auto& air=bp.mAir;
    auto position=mUnit->GetPosition();
    if (unsigned(sim.mTick)>unsigned(mFlightTimer)) {
        auto& random=sim.mRandom->mTwister;
        if (air.mCirclingDirChange) mCircleReverse=random.Integer(0,100)>50;
        float amplitude=air.mCirclingElevationChangeRatio*bp.mPhysics.mAttackElevation;
        mCircleElevation=float(RandomRange(random,-amplitude,amplitude));
        mCircleRadiusScale=float(RandomRange(random,air.mCirclingRadiusChangeMinRatio,
                                              air.mCirclingRadiusChangeMaxRatio));
        float ticks=air.mCirclingFlightChangeFrequency*10.f;
        int lo=int(std::floor(ticks));
        int hi=int(std::floor(air.mCirclingFlightChangeFrequency*2.f*10.f));
        mFlightTimer=int(unsigned(sim.mTick)+random.Integer(unsigned(lo),unsigned(hi)));
    }
    Vec focus=mDestination;
    float radius=air.mStartTurnDistance*mCircleRadiusScale;
    bool inRange=false;
    if (auto* build=mUnit->mBuildTarget.Get(); build && !mUnit->HasCategory("PARALLELBUILDER") &&
        (mUnit->HasState(UNITSTATE_Building) || mUnit->HasState(UNITSTATE_Repairing))) {
        focus=build->mVariable.mTransform28.position;
    } else if (target.IsValid() && mUnit->mAttacker) {
        auto& attacker=*mUnit->mAttacker;
        focus=target.Position(false);
        inRange=attacker.InRange(*mUnit,target);
        if (auto* w=attacker.SelectWeapon(*mUnit,target)) {
            float reach=w->mAttributes.mMaxRadius;
            radius=reach*mCircleRadiusScale;
            auto* e=target.Resolve();
            auto* unit=e?e->AsUnit():nullptr;
            auto* nav=unit?unit->mNavigationAgent:nullptr;
            if (nav && (nav->mPositionFlags&1)) {
                radius*=air.mCirclingRadiusVsAirMult;
                if (unit->mUnknown9AF) {
                    float diameter=nav->mRadius*2.f*mCircleRadiusScale;
                    if (reach>diameter && diameter>radius) radius=diameter;
                }
            }
        }
    }

    focus.y=position.y;
    Vec heading{focus.x-position.x,0,focus.z-position.z};
    if (heading.x*heading.x+heading.z*heading.z<1.e-6f) heading={1,0,0};
    draw::Normalize(heading);
    static const auto reverse=draw::RotationY(-draw::HalfPi);
    auto tangent=(mCircleReverse?reverse:QuarterTurn()).Rotate(heading);
    auto radial=tangent*air.mCirclingAirSpeed+position-focus;
    draw::SetMagnitude(radial,radius);
    auto point=radial+focus;
    float surface=sim.mMap->HighestAt(point);
    point.y=(mCircleElevation+bp.mPhysics.mAttackElevation)+surface;
    velocity=point-position;
    float length=float(draw::Sqrt(velocity.z*velocity.z+velocity.y*velocity.y+
                                  velocity.x*velocity.x));
    draw::SetMagnitude(velocity,air.mMaxAirspeed>length?length:air.mMaxAirspeed);
    if (!air.mCirclingOrientTowardsTarget && inRange) {
        static const auto left=draw::RotationY(-draw::Pi/3.f);
        static const auto right=draw::RotationY(draw::Pi/3.f);
        heading=(mCircleReverse?left:right).Rotate(heading);
    }
    BankAircraft(body,heading,out);
}
} // namespace Moho
