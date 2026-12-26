#include "NavigationSteer.h"
#include "SimPrecision.h"
#include "NavigationRoute.h"
#include "AimMath.h"
#include "DrawMath.h"
#include "PathSearch.h"
#include "RotationMath.h"
#include "../gpg/FloatMath.h"
#include <cmath>
#include <cstring>
#include <limits>
#include <stdexcept>

namespace Moho {
namespace {
using Vec=SCoordsVec2;
float Norm2(Vec v) { return v.x*v.x+v.z*v.z; }
float Facing(const NavigationAgent& a) {
    return a.mFacingX*a.mDirection.x+a.mFacingZ*a.mDirection.z;
}
float AngleDelta(float goal,float current) {
    constexpr float pi=3.14159274f;
    float change=goal-current;
    if (change>pi) change-=2*pi;
    else if (change< -pi) change+=2*pi;
    return change;
}

// 0xb360e0. When blocked and reversing, a previous turn can keep its
// sign even if the wrapped shortest turn has just switched direction.
bool Turn(NavigationAgent& a,float heading,float dt) {
    if (a.mCurrentHeading==heading) return true;
    float diff=AngleDelta(heading,a.mCurrentHeading);
    if (diff>=-.001f && diff<=.001f) {
        a.mUnknown24=0;
        a.StoreHeading(heading);
        return true;
    }
    const auto prior=a.mUnknown24;
    if ((a.mFlagsA8&1) && Facing(a)<0 && prior!=0) {
        if ((prior>0 && diff<0) || (prior<0 && diff>0)) diff=prior;
    } else a.mUnknown24=diff;
    float cap=a.mSteering.mTurnRate*dt,step=cap*diff;
    if (diff>0) {
        if (step>cap) step=cap;
        else if (step<.01f) step=diff<.01f ? diff : .01f;
    } else {
        if (step< -cap) step=-cap;
        else if (step>-.01f) step=diff>-.01f ? diff : -.01f;
    }
    a.StoreHeading(draw::WrapAngle(a.mCurrentHeading+step));
    if (a.mCurrentHeading!=heading) return false;
    a.mUnknown24=0;
    return true;
}

// 0xb466e0. Avoid blending antipodal directions to a zero vector.
void Blend(NavigationAgent& a,Vec to,float rate,float dt) {
    Vec from{a.mFacingX,a.mFacingZ};
    if (from.x==to.x && from.z==to.z) return;
    Vec change{to.x-from.x,to.z-from.z};
    float squared=Norm2(change);
    if (squared<1.e-6f) {
        a.mFacingX=to.x;
        a.mFacingZ=gpg::LoadX87(to.z);
        return;
    }
    if (squared>=3.999999f) change={to.z-from.x,-to.x-from.z};
    const float amount=rate*dt;
    from.x+=amount*change.x;
    from.z+=amount*change.z;
    NormalizePathDirection(from);
    a.mFacingX=from.x;
    a.mFacingZ=from.z;
}

// 0xb471b0, also inlined into 0xb46a30.
float TurnSpeed(const NavigationAgent& a) {
    auto& s=a.mSteering;
    float speed=s.mMaxSpeed;
    if (s.mTurnRate>0 && speed>s.mTurnRate*2) {
        float facing=Facing(a);
        if (facing<=.5f) speed=s.mTurnRate*2;
    }
    return speed;
}

// 0xb47220
bool Braking(const NavigationAgent& a,float distance,float dt,float& speed) {
    auto& s=a.mSteering;
    if (a.mUnknown50>0 && distance>a.mUnknown50) return false;
    if (s.mBrake>0 && (!(a.mFlags&1) || Facing(a)<=.5f)) {
        const float radius=s.mMaxSpeed/s.mTurnRate;
        if (radius>a.mUnknown6C && radius>distance) {
            float limit=distance/radius*.8f*s.mMaxSpeed;
            if (limit<speed) speed=limit;
        }
        float limit=BrakingSpeed(distance,s.mBrake);
        if (limit<speed) speed=limit;
    }
    float travel=speed*dt,remaining=distance-a.mUnknown6C;
    if (travel<remaining) return false;
    if (!(a.mFlags&1)) {
        if (remaining>0) {
            speed=remaining/travel*speed;
            if (speed<.03f) speed=.03f;
        } else speed=0;
    }
    return true;
}

float PushScale(const NavigationAgent& a,float distance) {
    if (distance>10.f) return 1;
    float radius=a.mRadius+a.mUnknown6C;
    return radius>=distance ? 0 : (distance-radius)*.1f;
}
bool AtGoal(NavigationAgent& a,float distance) {
    if (distance>a.mUnknown6C) return false;
    FinishNavigationAgent(a);
    return a.mSteering.mBrake==0 && a.mUnknown28>1 && a.mUnknown28!=4;
}
void SetFinalDirection(NavigationAgent& a,Vec delta,float distance) {
    if (distance>0 && a.mUnknown28!=4) {
        float scale=1.f/distance;
        a.mFacingX=delta.x*scale;
        a.mFacingZ=delta.z*scale;
    }
}
void AddVelocity(const NavigationAgent& a,Vec& v,float speed) {
    v.x+=a.mFacingX*speed;
    v.z+=a.mFacingZ*speed;
}

// 0xb46a30
bool Direct(NavigationAgent& a,Vec& v,Vec goal,float dt,float scale) {
    Vec delta{goal.x-a.mPosition.x,goal.z-a.mPosition.z};
    a.mSteering.mDistanceSquared=Norm2(delta);
    float distance=std::sqrt(a.mSteering.mDistanceSquared);
    if (AtGoal(a,distance)) return true;
    float speed=TurnSpeed(a);
    if (Braking(a,distance,dt,speed)) {
        SetFinalDirection(a,delta,distance);
        a.mUnknownDC=0;
    } else {
        if (distance!=0) {
            float inv=1.f/distance;
            delta={delta.x*inv,delta.z*inv};
        } else {
            float max=std::numeric_limits<float>::max();
            delta={max,max};
        }
        Blend(a,delta,a.mUnknown50>distance ? 8.f:4.f,dt);
        a.mUnknownDC=(a.mFlagsA8&1) ? 0:PushScale(a,distance);
    }
    AddVelocity(a,v,speed*scale);
    return false;
}

// 0xb46980 and 0xb37860
bool SlotVelocity(NavigationAgent& a,Vec& v,float dt,float& maximum) {
    auto group=a.mGroup.lock();
    if (!group || (a.mMotionFlags&1)) return false;
    auto& slots=group->mState.mSlots;
    auto i=a.mSteering.mGroupIndex;
    if (i>=slots.size() || !(slots[i].mFlags35&1)) return false;
    auto& slot=slots[i];
    maximum*=slot.mUnknown2C;
    auto goal=(group->mPlacementFlags&1) ? slot.mGoal : slot.mPrevious;
    Direct(a,v,goal,dt,slot.mUnknown2C);
    return true;
}

void FollowRoute(NavigationAgent& a,Vec& v,float dt);

void ApplyContact(NavigationAgent& a,Vec& v) {
    auto& s=a.mSteering;
    auto& push=s.mUnknownE8;
    if (a.mUnknownF0) {
        a.mFlagsD8|=2;
        if (a.mUnknownF0>2) push={};
        else if (s.mSpeed>.001f && a.mUnknownDC>.001f && !(a.mFlagsA8&1) &&
                 a.mFacingX*push.x+a.mFacingZ*push.z>0) {
            LimitSteeringSpeed(push,(a.mUnknownDC<1.f ? a.mUnknownDC*s.mMaxSpeed:s.mMaxSpeed)*2.f);
            v.x+=push.x;
            v.z+=push.z;
        }
    } else if (a.mFlagsD8&2) {
        push.x*=.8f;
        push.z*=.8f;
        v.x+=push.x;
        v.z+=push.z;
        if (Norm2(push)<=.1f) {
            a.mFlagsD8&=~2u;
            push={};
        }
    }
}

bool GroupReady(const NavigationAgent& a) {                                    // 0xb35a30
    auto group=a.mGroup.lock();
    return !group || (group->mPlacementFlags&3)==3;
}
} // namespace

// 0xb46800 and 0xb468c0 compare the x87 root with the 0.001f threshold.
// Worker precision can put the root exactly on the boundary.
void AddPointVelocity(const NavigationAgent& a,Vec& v,Vec point,bool away) {
    float x=away ? a.mPosition.x-point.x : point.x-a.mPosition.x;
    float z=away ? a.mPosition.z-point.z : point.z-a.mPosition.z;
    float square=z*z+x*x;
    double length=SimPrecision::Single() ? std::sqrt(square) : draw::Sqrt(square);
    if (!(length>.001f)) return;
    float inv=1.f/float(length),speed=a.mSteering.mMaxSpeed;
    v.x=gpg::AddOrdered(v.x,speed*(inv*x));
    v.z=gpg::AddOrdered(v.z,inv*z*speed);
}

float BrakingSpeed(float distance,float brake) {
    return brake>=distance ? distance : std::sqrt(brake*distance*2.f);
}

bool AdvanceNavigationAgent(NavigationAgent& a,float dt) {
    auto& s=a.mSteering;
    Vec v=s.mVelocity;
    const Vec zero{};
    if (std::memcmp(&v,&zero,sizeof(v))) s.mVelocity={};
    float maximum=s.mMaxSpeed;
    switch (a.mUnknown28) {
    case 1:
        if (!SlotVelocity(a,v,dt,maximum)) {
            if (s.mFlags4D&1) Direct(a,v,s.mGoal,dt,1.f);
            else FollowRoute(a,v,dt);
        }
        ApplyContact(a,v);
        break;
    case 2:
        if (a.mFlags&1) a.mUnknown28=4;
        else if (s.mSpeed==0) {
            if (a.mCurrentHeading!=a.mHeading) {
                if (!Turn(a,a.mHeading,dt)) return false;
                a.SetHeading(a.mHeading);
            }
            a.mUnknown28=GroupReady(a) ? 5 : 3;
            return false;
        }
        break;
    case 3:
        if (GroupReady(a)) a.mUnknown28=5;
        break;
    case 4:
        ++s.mUnknown55;
        v.x+=a.mDirection.x*maximum;
        v.z+=a.mDirection.z*maximum;
        if (s.mUnknown55>5 || !a.HasGroup() || !GroupReady(a)) a.mUnknown28=5;
        break;
    default:
        if (a.mCurrentHeading!=a.mHeading) {
            Turn(a,a.mHeading,dt);
            if (a.mUnknown28==0) {
                float diff=AngleDelta(a.mHeading,a.mCurrentHeading);
                if (diff>.1f || diff<-.1f) return false;
                a.SetHeading(a.mCurrentHeading);
                a.mUnknown28=1;
            }
        }
        break;
    }
    float squared=Norm2(v),speed=std::sqrt(squared);
    if (speed+.001f>maximum) speed=maximum;
    float change=speed-s.mSpeed;
    if (change!=0) {
        if (change<0) {
            if (s.mBrake>0 && change< -(s.mBrake*dt)) change=-(s.mBrake*dt);
        } else if (s.mAccel>0 && change>s.mAccel*dt) change=s.mAccel*dt;
        s.mSpeed+=change;
    }
    if (squared>0) Turn(a,float(draw::Atan2(v.x,v.z)),dt);
    if (!(s.mSpeed>0)) return false;
    const float distance=s.mSpeed*dt;
    a.mDisplacement.x+=a.mDirection.x*distance;
    a.mDisplacement.z+=a.mDirection.z*distance;
    return true;
}

namespace {
void FollowRoute(NavigationAgent& a,Vec& v,float dt) {
    auto& s=a.mSteering;
    // Keep the original route alive while RefreshAgentRoute replaces the
    // agent's handles. This step still uses the grid selected on entry.
    auto route=a.mRoutes[0] ? a.mRoutes[0]:a.mRoutes[1];
    if (!route || !route->State().mDirections) {
        if (route && (a.mPositionFlags&2) && RouteNeedsRefresh(*route))
            UpdateRouteStart(*route,a.mAgentId,a.mCell);
        Direct(a,v,s.mGoal,dt,1.f);
        return;
    }

    auto& grid=*route->State().mDirections;
    auto current=ClampToPathGrid(grid,a.mCell);
    RefreshAgentRoute(a);
    auto bits=grid.At(current);
    auto goal=route->State().mGoal;
    if (bits&0x80) {
        Direct(a,v,goal,dt,1.f);
        return;
    }

    Vec delta{goal.x-a.mPosition.x,goal.z-a.mPosition.z};
    s.mDistanceSquared=Norm2(delta);
    float speed=TurnSpeed(a);
    if (!(bits&0x10)) {
        SOCellPos nearest;
        if ((a.mPositionFlags&2) && NearestRouteCell(grid,nearest,current)) {
            Vec dir{float(nearest.x-current.x),float(nearest.z-current.z)};
            NormalizePathDirection(dir);
            a.mFacingX=dir.x;
            a.mFacingZ=dir.z;
            a.mUnknown56=PathDirectionIndex(dir);
        }
    } else if (s.mDistanceSquared>400.f) {
        if ((a.mPositionFlags&2) || a.mUnknown56==16) a.mUnknown56=bits&15;
        Blend(a,PathDirection(a.mUnknown56),8.f,dt);
        a.mUnknownDC=(a.mFlagsA8&1) ? 0:1;
    } else {
        float distance=std::sqrt(s.mDistanceSquared);
        if (AtGoal(a,distance)) return;
        if (Braking(a,distance,dt,speed)) {
            SetFinalDirection(a,delta,distance);
            a.mUnknownDC=0;
        } else {
            if (a.mPositionFlags&2) {
                if (!route->State().mActiveCosts) throw std::logic_error("navigation route has no cost grid");
                unsigned length=(s.mFlags74&1) ? 0x7fffffffu:4u;
                bool blocked=PathSearch(*route->State().mActiveCosts).LineBlocked(a.mCell,a.mGoalCell,2,length,1);
                s.mFlags74=(s.mFlags74&~1u)|unsigned(blocked);
            }
            if (s.mFlags74&1) Blend(a,PathDirection(bits),8.f,dt);
            else if (distance>0) {
                // Unlike the short braking branch, an unblocked final
                // approach can still redirect speed-through agents.
                float inv=1.f/distance;
                a.mFacingX=delta.x*inv;
                a.mFacingZ=delta.z*inv;
            }
            a.mUnknownDC=PushScale(a,distance);
        }
    }
    AddVelocity(a,v,speed);
}
} // namespace
} // namespace Moho
