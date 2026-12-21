#include "UnitMotion.h"
#include "AiAttacker.h"
#include "AiNavigator.h"
#include "BoundsTree.h"
#include "CUnitCommand.h"
#include "CommandNavigation.h"
#include "DrawBounds.h"
#include "FlightNavigation.h"
#include "GridLine.h"
#include "LuaVectorMath.h"
#include "NavigationAgent.h"
#include "NavigationRoute.h"
#include "PhysBody.h"
#include "RotationMath.h"
#include "SharedRandom.h"
#include "SimConsole.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitTerrain.h"
#include <limits>

namespace Moho {
namespace {
using Vec=gpg::Vector3;

bool Displaced(const NavigationAgent& a) {
    return a.mDisplacement.x!=0 || a.mDisplacement.z!=0;
}

struct FlightStep {
    CUnitMotion& m;
    Unit& unit;
    const RUnitBlueprintAir& air;
    Sim& sim;
    const STIMap& map;
    SPhysBody& body;
    NavigationAgent* agent;
    VTransform& pose;
    ELayer layer;
    bool landing,through=false;
    Vec forward{},destination{},arrival{},delta{};
    float distance=0,speed=0;

    explicit FlightStep(CUnitMotion& motion,VTransform& transform)
        : m(motion),unit(*m.mUnit),air(unit.GetUnitBlueprint()->mAir),
          sim(*unit.mSim),map(*sim.mMap),body(unit.RequireBody()),agent(unit.mNavigationAgent),
          pose(transform),layer(unit.mVariable.mLayer),
          landing(m.mTargetLayer!=LAYER_None && m.mTargetLayer!=LAYER_Air),
          destination(m.mDestination),arrival(m.mDirection) {
        auto axis=draw::RotationAxes(unit.GetTransform().rotation).row[2];
        float length=float(draw::Sqrt(axis.z*axis.z+axis.x*axis.x));
        if (length>0) forward=Vec{axis.x,0,axis.z}*(1.f/length);
        auto v=unit.GetVelocity();
        speed=float(draw::Sqrt(v.z*v.z+v.x*v.x));
        body.SetTransform(pose);
    }

    // 0x7b9637. A landed unit can hand control of its pose back to the
    // path planner without advancing the physics body this tick.
    bool FollowAgent() {
        if (!agent) return true;
        auto& a=*agent;
        if (auto group=a.mGroup.lock(); group && (group->mFlags&1) && !(a.mMotionFlags&1)) {
            SCoordsVec2 goal,dir;
            if (FlightGoal(a,goal,dir)) {
                destination.x=goal.x;destination.z=goal.z;
                arrival={dir.x,0,dir.z};
            }
        }
        if (a.mBucketId==0xffff && m.mCarrierApproach!=1 && m.mCarrierApproach!=2)
            RefreshNavigationLayer(unit);
        if (landing) {
            if (layer==LAYER_Land) {
                pose.rotation=draw::RotationY(a.mCurrentHeading);
                pose.position.x=a.mPosition.x;
                pose.position.z=a.mPosition.z;
                if (a.mUnknown28>1 && a.mUnknown28!=4) return false;
            } else {
                if (a.mBucketId==0xffff) RefreshNavigationLayer(unit);
                m.mDestination.x=destination.x=a.mPosition.x;
                m.mDestination.z=destination.z=a.mPosition.z;
            }
        } else if (a.mUnknown28<=1 && (!a.HasGroup() || (a.mMotionFlags&1))) {
            TryReuseRoute(a,PMT_Air,{destination.x,destination.z});
        }
        if (Displaced(a)) {
            destination.x+=a.mDisplacement.x;
            destination.z+=a.mDisplacement.z;
        }
        return true;
    }

    void ClearLandingFailure() {
        if (unit.HasState(UNITSTATE_CannotFindPlaceToLand)) {
            unit.mUnitVariable.mUnknown20&=~(1LL<<UNITSTATE_CannotFindPlaceToLand);
            UpdateCommandSpeed(unit);
        }
    }

    bool FixedHeight() const {
        return m.mUnknown5C!=std::numeric_limits<float>::infinity();
    }

    void AutoLand() {
        int delay=FloorToInt(air.mAutoLandTime*10.f);
        if (landing || m.mLastIdleTick<=0 || delay<=0 ||
            int(sim.mTick)<=int(unsigned(m.mLastIdleTick)+unsigned(delay))) return;
        if (!FixedHeight()) {
            auto site=destination;
            if (!FindLandingSite(sim,site)) {
                m.mLastIdleTick=sim.mTick;
                UpdateCommandSpeed(unit);
                return;
            }
            if (site.x!=destination.x || site.z!=destination.z) {
                m.mDestination=destination=site;
                if (unit.mNavigator) unit.mNavigator->SetMoving(true);
                m.mLastIdleTick=sim.mTick;
                return;
            }
            m.mDirection=arrival;
        }
        ClearLandingFailure();
        landing=true;
        m.mTargetLayer=LAYER_Land;
    }

    // Select the vertical goal before terrain lookahead. Landing uses the
    // terrain at the destination, even when the aircraft is over a platform.
    float ChooseAltitude() {
        float floor=map.HighestAt(pose.position);
        auto& flags=unit.mUnitVariable.mUnknown20;
        if (distance>air.mStartTurnDistance && m.mCarrierApproach!=2) {
            arrival=delta;
            m.mTargetAltitude=m.FlightElevation();
            flags&=~((1LL<<UNITSTATE_MovingUp)|(1LL<<UNITSTATE_MovingDown));
            ClearLandingFailure();
        } else {
            AutoLand();
            arrival=draw::CompareVectorBytes(arrival,{}) ? draw::Unit(arrival):forward;
            if (landing) {
                flags|=1LL<<UNITSTATE_MovingDown;
                if (FixedHeight())
                    m.mTargetAltitude=float(m.mUnknown5C-map.TerrainHeight(destination.x,destination.z));
                else if (m.TransportHover() || m.mVertical==VerticalMotion::Hover)
                    m.mTargetAltitude=air.mTransportHoverHeight;
                else if (distance<.5f || m.mVertical==VerticalMotion::Bottom)
                    m.mTargetAltitude=0;
                else m.mTargetAltitude=m.FlightElevation()*.5f;
            } else {
                m.mTargetAltitude=m.FlightElevation();
                flags&=~(1LL<<UNITSTATE_MovingUp);
                if (agent && Displaced(*agent)) {
                    m.mDestination.x=pose.position.x+agent->mDisplacement.x;
                    m.mDestination.z=pose.position.z+agent->mDisplacement.z;
                }
            }
        }
        return landing ? float(map.TerrainHeight(destination.x,destination.z)):floor;
    }

    void ScaleHorizontal(float scale) {
        delta.x*=scale;
        delta.z*=scale;
    }

    // 0x7ba007. Limit climb and descent independently. A second terrain
    // sample at half range slows the aircraft on a steep approach.
    void LookAhead(float floor) {
        auto& pos=pose.position;
        float invalid=std::numeric_limits<float>::max();
        auto direction=distance!=0 ? delta*(1.f/distance):Vec{invalid,invalid,invalid};
        float range=unit.GetAttributes().mValues[2]*air.mMaxAirspeed*5.f;
        if (range>distance) range=distance;
        float ahead=floor;
        if (range>1) {
            SIM_RegisterVariables();
            auto& var=dynamic_cast<TSimConVar<float>&>(*CSimConCommand::Find("AirLookAheadMult"));
            auto sample=[&](float d) { return map.HighestAt(pos+direction*(d*var.Get(sim))); };
            ahead=sample(range);
            float rise=ahead-pos.y;
            if (rise<0) rise=0;
            if (rise>air.mLiftFactor) {
                range*=.5f;
                rise=sample(range)*1.5f-pos.y;
                if (rise<0) rise=0;
                float scale=(range-rise)/range;
                if (!(scale>.2f)) scale=.2f;
                ScaleHorizontal(scale*scale);
            }
        }
        float step=air.mLiftFactor*.1f;
        if (m.mSurface>ahead && !landing) step*=.5f;
        float next=m.mSurface+step;
        if (next>ahead) next=ahead;
        if (m.mSurface-step>next) next=m.mSurface-step;
        m.mSurface=next;
        float altitude=pos.y-floor;
        m.mVerticalOffset=altitude>0 ? altitude:0;
        delta.y=m.mSurface+m.mTargetAltitude-pos.y;
        if (landing && delta.y<0) {
            if (unit.HasCategory("TRANSPORTATION")) {
                if (delta.y> -3.f) delta.y=-3.f;
            } else {
                delta.y*=.5f;
                if (delta.y> -.25f) delta.y=-.25f;
            }
        }
    }

    // Return true on touchdown. Loaded transports stay in a hover and
    // continue through the force integrator.
    bool TouchDown() {
        if (m.mFlightMode) return false;
        if (landing && m.LandingMode()) {
            if (distance<.5f && (m.mVerticalOffset-m.mTargetAltitude<.1f || layer==m.mTargetLayer)) {
                ChangeUnitLayer(unit,m.mTargetLayer);
                unit.mUnitVariable.mUnknown20&=~((1LL<<UNITSTATE_MovingUp)|(1LL<<UNITSTATE_MovingDown));
                if (m.TransportHover()) m.SetVerticalMotion(VerticalMotion::Hover);
                else {
                    m.SetVerticalMotion(VerticalMotion::Bottom);
                    m.mDestination=unit.GetPosition();
                    m.mPriorAirVelocity=body.mVelocity;
                    body.mVelocity={};
                    body.mAngularMomentum={};
                    return true;
                }
            }
            return false;
        }
        if (m.mVertical==VerticalMotion::Bottom || m.mVertical==VerticalMotion::Hover)
            unit.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_MovingUp;
        if (m.mTargetAltitude>0 && m.mTargetAltitude*.5f>m.mVerticalOffset &&
            unit.mGuardState->goalMargin*(.8f*.1f)>float(draw::Length(body.mVelocity))) {
            float scale=m.mVerticalOffset/m.mTargetAltitude;
            ScaleHorizontal(scale>1 ? 1:scale);
        }
        return false;
    }

    void Events() {
        bool far=distance>air.mStartTurnDistance;
        if (!far) m.SetTurnMotion(TurnMotion::Straight);
        else {
            auto v=draw::Unit({delta.x,0,delta.z});
            if (forward.DotReverse(forward)>1.e-6f && v.Dot(v)>1.e-6f) {
                float dot=v.x*forward.x+v.z*forward.z+v.y*forward.y;
                m.SetTurnMotion(dot<.5f ? TurnMotion::SharpTurn:
                                dot>.95f ? TurnMotion::Straight:TurnMotion::Turn);
            }
        }
        if (unit.HasState(UNITSTATE_MovingDown)) m.SetVerticalMotion(VerticalMotion::Down);
        else if (unit.HasState(UNITSTATE_MovingUp)) m.SetVerticalMotion(VerticalMotion::Up);
        else if (m.mVertical!=VerticalMotion::Hover) m.SetVerticalMotion(VerticalMotion::Top);

        if (far || through || m.mFlightMode) m.SetHorizontalMotion(HorizontalMotion::Cruise);
        else if (unit.mGuardState->goalMargin*(.05f*.1f)>speed)
            m.SetHorizontalMotion(HorizontalMotion::Stopped);
    }

    FlightForces Steer() {
        unit.mUnitVariable.mUnknown20&=~(1LL<<UNITSTATE_MakingAttackRun);
        SCommandTarget target;
        if (auto* attacker=unit.mAttacker) {
            target=attacker->DesiredTarget();
            if (target.IsValid() && attacker->CanTarget(unit,target) && air.mWinged)
                m.PlanAttackRun(forward,target,delta);
        }
        if (!target.IsValid()) m.mTurnTicks=m.mFlightMode=0;
        auto forces=m.AirForces(body,delta,draw::Unit(delta),forward,arrival,target);
        Events();
        return forces;
    }

    // The original records the random angular impulse on the motion
    // controller, leaving both force vectors for this step at zero.
    void BeginFall() {
        ChangeUnitLayer(unit,LAYER_Air);
        m.SetMotionState(MotionState::Ballistic);
        auto axis=[&](float inertia,float limit) {
            float range=inertia>limit ? limit:inertia;
            if (!(range>.25f)) range=.25f;
            return RandomRange(sim.mRandom->mTwister,-range,range);
        };
        auto v=body.mInverseInertia;
        // 0x7b9b02 keeps Z on the x87 stack through division. X and Y
        // have already been rounded to 32-bit floats.
        float x=float(axis(v.x,1)),y=float(axis(v.y,1));
        double z=axis(v.z,3);
        m.mAngularMomentum=body.mRotation.Rotate({x/v.x,y/v.y,float(z/v.z)});
    }

    void Run() {
        if (!FollowAgent()) return;
        delta={destination.x-pose.position.x,0,destination.z-pose.position.z};
        distance=float(draw::Sqrt(delta.x*delta.x+delta.z*delta.z));
        through=agent && (agent->mFlags&1);
        auto maximum=unit.mGuardState->goalMargin;
        draw::SetMagnitude(delta,through || distance>maximum ? maximum:distance);
        FlightForces forces{};
        if (unit.IsDead() && (layer==LAYER_Air || m.TransportHover())) BeginFall();
        else {
            LookAhead(ChooseAltitude());
            if (TouchDown()) return;
            forces=Steer();
        }
        m.mPriorAirVelocity=body.mVelocity;
        body.AdvanceForces(.1f,forces.force,forces.torque);
        if (m.CheckGroundContact() && landing && distance<.5f) ChangeUnitLayer(unit,m.mTargetLayer);
        else if (m.mVertical!=VerticalMotion::Hover) ChangeUnitLayer(unit,LAYER_Air);
        pose=body.GetTransform();
        if (agent) {
            agent->StorePosition({pose.position.x,agent->mPosition.y,pose.position.z});
            auto dir=draw::RotateZ(pose.rotation);
            agent->StoreDirection({dir.x,dir.z});
        }
    }
};
} // namespace

void CUnitMotion::AdvanceAir(VTransform& pose) {
    FlightStep(*this,pose).Run();
}
} // namespace Moho