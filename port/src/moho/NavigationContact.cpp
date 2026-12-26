#include "NavigationContact.h"
#include "SimPrecision.h"
#include "NavigationSteer.h"
#include "PathSearch.h"
#include <cmath>
#include <limits>

namespace Moho {
namespace {
using Agent=NavigationAgent;
using Vec=SCoordsVec2;

bool Moving(const Agent& a) { return a.mUnknown28<=1 || a.mUnknown28==4; }    // 0x65f860
bool AtGoal(const Agent& a) { return a.mUnknown28>=2 && a.mUnknown28<=5; }     // 0x65f890
bool Equal(SOCellPos a,SOCellPos b) { return a.x==b.x && a.z==b.z; }
float Squared(Vec d) { return d.z*d.z+d.x*d.x; }
Vec Offset(Vec goal,const Agent& a) {
    return {goal.x-a.mPosition.x,goal.z-a.mPosition.z};
}
Vec Scale(Vec d,float k) { return {d.x*k,d.z*k}; }
Vec Normal(Vec d,float length) {
    if (length!=0) return Scale(d,1.f/length);
    constexpr auto invalid=std::numeric_limits<float>::max();
    return {invalid,invalid};
}
void Add(Vec& a,Vec b) { a.x+=b.x;a.z+=b.z; }
void Subtract(Vec& a,Vec b) { a.x-=b.x;a.z-=b.z; }

struct Avoidance {
    bool first=false,second=false;
    Avoidance(const Agent& a,const Agent& b) {
        auto ma=Moving(a),mb=Moving(b);
        if (!ma && !mb) return;
        if (auto g=a.mGroup.lock();g && g==b.mGroup.lock()) return;
        first=ma && (a.mFlagsD8&1);
        second=mb && (b.mFlagsD8&1);
        if (!first && !second) {
            first=ma && a.mPriority<=b.mPriority;
            second=mb && b.mPriority<=a.mPriority;
        }
    }
};

// The pair shares one normal, from the second agent towards the first.
// The sign tests on the second agent are reversed, including the tie at zero.
void SteerAround(Agent& a,Vec n,bool first,bool touching,float gap) {
    if (!touching && !(a.mPadding>gap)) return;
    auto dir=a.mDirection;
    float dot=dir.z*n.z+dir.x*n.x;
    if (!(first ? dot<0 : dot>0)) return;
    float determinant=dir.z*n.x-dir.x*n.z;
    Vec side=(first ? determinant<0 : determinant>0) ? Vec{-n.z,n.x}:Vec{n.z,-n.x};
    float k=touching ? 1.f : 1.f-gap/a.mPadding;
    Vec turn=Scale(side,k);
    auto& response=a.mSteering.mUnknownE8;
    if (first) Subtract(response,turn);
    else Add(response,turn);
    Add(response,Scale({a.mFacingX,a.mFacingZ},k*.33f));
    ++a.mUnknownF0;
}

void Separate(Agent& a,Agent& b,Vec n,float distance,float radius,float depth) {
    bool soft=((a.mUnknown05&2) && Moving(a)) || ((b.mUnknown05&2) && Moving(b));
    bool flagA=a.mUnknown05&1,flagB=b.mUnknown05&1;
    bool both=flagA==flagB && a.mPriority==b.mPriority;
    bool moveA=flagA!=flagB ? flagA : a.mPriority<b.mPriority;
    if (soft) {
        auto correction=Scale(n,distance/radius);
        if (both || moveA) Add(a.mCorrection,correction);
        if (both || !moveA) Subtract(b.mCorrection,correction);
        return;
    }

    auto push=Scale(n,depth+.001f);
    if (!both) {
        if (moveA) { Add(a.mPush,push);++a.mUnknownF2; }
        else { Subtract(b.mPush,push);++b.mUnknownF2; }
        return;
    }
    ++a.mUnknownF2;
    ++b.mUnknownF2;
    auto ma=Moving(a),mb=Moving(b);
    if (ma==mb) {
        auto half=Scale(push,.5f);
        Add(a.mPush,half);
        Subtract(b.mPush,half);
    } else if (ma) Subtract(b.mPush,push);
    else Add(a.mPush,push);
}
} // namespace

void CheckContactGoal(Agent& a,const Agent& other,float radius) {
    if ((a.mSteering.mFlags80&1) || a.mUnknown28>=4) return;
    bool success=(Equal(a.mGoalCell,other.mGoalCell) && AtGoal(other)) || (a.mFlags&1);
    auto goal=a.mSteering.mGoal;
    auto group=a.mGroup.lock();
    if (group && (group->mPlacementFlags&1)) {
        auto& slots=group->mState.mSlots;
        if (a.mSteering.mGroupIndex>=slots.size()) return;
        auto& slot=slots[a.mSteering.mGroupIndex];
        if (slot.mFlags35&1) {
            if (!(slot.mFlags35&2) && (group==other.mGroup.lock() ||
                                     (Moving(other) && !AtGoal(other)))) return;
            goal=slot.mGoal;
        }
        if (Squared(Offset(goal,other))>=100) return;
    } else if (a.mSteering.mDistanceSquared>=100) return;
    if (radius*radius>Squared(Offset(goal,other))) StopNavigationAgent(a,success,false);
}

void ResolveContact(Agent& a,Agent& b) {
    if (!(a.mCollisionMask&b.mCollisionMask)) return;
    auto delta=Offset({a.mPosition.x,a.mPosition.z},b);
    float sq=Squared(delta);
    float radius=b.mRadius+a.mRadius;
    float outer=(b.mPadding>a.mPadding ? b.mPadding:a.mPadding)+radius;
    if (sq>outer*outer) return;

    // Coincident centers use the last cell crossing, then the perpendicular
    // of the first agent's current direction if it stayed in one cell.
    if (sq<=1.e-6f) {
        sq=1.e-6f;
        if (Equal(a.mPreviousCell,a.mCell)) delta={a.mDirection.z,-a.mDirection.x};
        else {
            delta={float(a.mCell.x-a.mPreviousCell.x),float(a.mCell.z-a.mPreviousCell.z)};
            NormalizePathDirection(delta);
        }
        delta=Scale(delta,.001f);
    }
    Avoidance steer(a,b);
    bool touching=radius*radius>=sq;
    if (!touching && !steer.first && !steer.second) return;
    // 0xb45990 keeps the root on the x87 stack for the overlap depth.
    // In PC worker mode it is rounded before subtracting from the radius.
    auto exactLength=SimPrecision::Single() ? std::sqrt(sq)
                                            : std::sqrt(static_cast<long double>(sq));
    float length=float(exactLength);
    Vec n=Normal(delta,length);
    if (touching) Separate(a,b,n,length,radius,float(radius-exactLength));
    if (steer.first) SteerAround(a,n,true,touching,length-radius);
    if (steer.second) SteerAround(b,n,false,touching,length-radius);
    if (touching) {
        CheckContactGoal(a,b,radius);
        CheckContactGoal(b,a,radius);
    }
}
} // namespace Moho
