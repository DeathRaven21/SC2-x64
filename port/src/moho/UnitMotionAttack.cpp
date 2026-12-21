#include "UnitMotion.h"
#include "BoundsTree.h"
#include "CUnitCommand.h"
#include "GridLine.h"
#include "LuaVectorMath.h"
#include "NavigationGoal.h"
#include "PhysBody.h"
#include "SharedRandom.h"
#include "SimArmy.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <cmath>
#include <limits>

namespace Moho {
namespace {
using Vec=gpg::Vector3;
Vec MapCenter(const STIMap& map) {                                            // 0x703770
    return {float(map.Width())*.5f,0,float(map.Height())*.5f};
}

bool MovingAirTarget(const SCommandTarget& target) {
    if (!target.IsAir()) return false;
    auto& v=target.mEntity.Get()->mVariable;
    return draw::CompareVectorBytes(v.mTransform28.position,v.mTransform44.position)!=0;
}

int ToInt(float f) {
    return f>=-0x1p31f && f<0x1p31f ? int(f):std::numeric_limits<int>::min();
}
float FacingDot(Vec v,Vec facing) {
    return v.z*facing.z+v.y*facing.y+v.x*facing.x;
}
} // namespace

void CUnitMotion::PlanAttackRun(Vec forward,const SCommandTarget& target,Vec& desired) {
    auto& u=*mUnit;
    auto& sim=*u.mSim;
    auto& air=u.GetUnitBlueprint()->mAir;
    auto& factors=u.GetAttributes().mValues;
    auto tick=unsigned(sim.mTick);
    auto& rng=sim.mRandom->mTwister;
    float cruise=factors[2]*air.mMaxAirspeed;
    float slow=factors[2]*air.mMinAirspeed;
    bool fullMap=u.mArmy->Flag194();
    auto position=u.GetPosition();
    Vec delta=target.Position(false)-position;
    float flat=delta.x*delta.x+delta.z*delta.z;
    float distance=float(draw::Sqrt(flat+delta.y*delta.y));
    float horizontal=float(draw::Sqrt(flat));
    auto direction=distance>0 ? delta*(1.f/distance):Vec{};
    float trigger=factors[7]*air.mBreakOffTrigger;
    float retreat=factors[8]*air.mBreakOffDistance;

    // Mode 7 waits for a five-unit margin before it permits another
    // engagement. Only an airborne target can force this recovery mode.
    if (mFlightMode!=7 || WithinMap(*sim.mMap,position,5.f,fullMap)) {
        auto flatDirection=draw::Unit({direction.x,0,direction.z});
        float facing=FacingDot(flatDirection,forward);
        bool linedUp=facing>(mFlightMode==3 ? 0.f:.866f);
        if (target.IsAir() && !WithinMap(*sim.mMap,position,0.f,fullMap)) {
            mFlightMode=7;
        } else if ((mFlightMode==1 && trigger>distance) ||
                   (air.mBreakOffIfNearNewTarget && !mFlightMode && retreat>horizontal) ||
                   (mFlightMode==2 && facing<0) ||
                   mTurnTicks>FloorToInt(air.mSustainedTurnThreshold*10.f)) {
            mFlightMode=6;
            int start=ToInt(std::ceil((retreat/cruise)*10.f));
            int end=ToInt(float(start)*air.mRandomBreakOffDistanceMult);
            mFlightTimer=int(tick+rng.Integer(unsigned(start),unsigned(end)));
        } else if (unsigned(mFlightTimer)<tick || (linedUp && mFlightMode!=6)) {
            if (linedUp) {
                mFlightMode=1;
                if (MovingAirTarget(target) &&
                    FacingDot(draw::RotateZ(target.mEntity.Get()->mVariable.mTransform28.rotation),forward)>0)
                    mFlightMode=2;
            } else if ((unsigned(mFlightTimer)<tick && mFlightMode!=2) ||
                       (FacingDot(direction,forward)<0 && mFlightMode>=2 && mFlightMode<=5)) {
                mFlightMode=int(rng.Integer(3,6));
                int first=FloorToInt(air.mRandomMinChangeCombatStateTime*10.f);
                int last=FloorToInt(air.mRandomMaxChangeCombatStateTime*10.f);
                mFlightTimer=int(tick+rng.Integer(unsigned(first),unsigned(last)));
            }
        }
    }

    float speed=cruise;
    switch (mFlightMode) {
    case 1:
    case 2: {
        u.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_MakingAttackRun;
        auto* e=target.IsMobile()?target.Resolve():nullptr;
        if (e) {
            float ahead=air.mPredictAheadForBombDrop;
            if (!(ahead>0) || e->mVariable.mLayer==LAYER_Air) ahead=1;
            desired=PredictPosition(e->AsUnit(),ahead)-position;
        } else desired=direction*distance;
        if (mFlightMode==2 && MovingAirTarget(target)) speed=slow>distance ? slow:distance;
        break;
    }
    case 3:
    case 4:
    case 5:
        mTurnTicks=int(unsigned(mTurnTicks)+1);
        desired=direction*distance;
        if (mFlightMode!=5) speed=slow;
        break;
    case 6:
        u.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_MakingAttackRun;
        mTurnTicks=0;
        desired={-direction.x*retreat,-direction.y*retreat,-direction.z*retreat};
        desired.y=AttackAltitude(desired,target);
        return;
    case 7:
        mTurnTicks=0;
        desired=MapCenter(*sim.mMap)-position;
        break;
    default:
        return;
    }
    desired.y=AttackAltitude(desired,target);
    draw::SetMagnitude(desired,speed);
}
} // namespace Moho
