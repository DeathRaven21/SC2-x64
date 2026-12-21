#include "ProjectileCollision.h"
#include "ProjectileImpact.h"
#include "Projectile.h"
#include "BuildOccupancy.h"
#include "EntityRuntime.h"
#include "EntityScript.h"
#include "EntitySpatial.h"
#include "Frustum.h"
#include "HeightMap.h"
#include "PointSegmentDistance.h"
#include "Shield.h"
#include "SimArmy.h"
#include "STIMap.h"
#include "Unit.h"
#include <cmath>
#include <limits>

namespace Moho {
namespace {
using Vec=gpg::Vector3;
using Segment=draw::Segment3f;

void TestSurface(Projectile& p,const STIMap& map,const Segment& segment,float length,float water) {
    const auto& from=p.mVariable.mTransform28.position;
    const auto& to=p.mPendingCoords.position;
    bool entering=false;
    if (p.mUnderwater) {
        if (to.y>water) {
            ChangeEntityLayer(p,LAYER_Air);
            CallEntityMethod(p,"OnExitWater");
            p.mUnderwater=false;
        }
    } else if (to.y<water) {
        ChangeEntityLayer(p,LAYER_Water);
        CallEntityMethod(p,"OnEnterWater");
        entering=!p.mUnderwater;
        p.mUnderwater=true;
    }
    if (p.mDestroyOnWater && entering) {
        // 0x1079760, 0x1079740 set the two limits of this unbounded ray.
        constexpr auto inf=std::numeric_limits<float>::infinity();
        draw::Ray ray{from,draw::Unit(to-from),-inf,inf};
        SurfaceContact at{std::numeric_limits<float>::quiet_NaN(),0,0};
        auto hit=IntersectPlane(ray,{{0,1,0},water},&at);
        bool valid=HasCoordinates(hit);
        p.mImpactPosition=valid ? hit:from;
        p.mImpactTime=valid ? at.time/length:0;
        p.mImpactKind=IMPACT_Water;
    }
    // The terrain query reconstructs its origin from the segment. This
    // rounding can affect grazing hits at the beginning of the interval.
    draw::Ray ray{segment.center-segment.direction*segment.extent,segment.direction,0,length};
    constexpr float invalid=std::numeric_limits<float>::quiet_NaN();         // 0x1064720
    draw::Point2 at{invalid,invalid};
    auto hit=map.Heights().Intersect(ray,&at);
    if (HasCoordinates(hit) && (p.mImpactTime<0 || at.x<p.mImpactTime*length)) {
        p.mImpactTime=at.x/length;
        p.mImpactPosition=hit;
        p.mImpactKind=IMPACT_Terrain;
    }
}
float Squared(Vec v) { return v.x*v.x+v.y*v.y+v.z*v.z; }

void TestUnshapedTarget(Projectile& p,Entity& other,const Segment& line) {
    draw::DistVector3Segment3 query(other.mVariable.mTransform28.position,line);
    auto distance=query.GetSquared();
    if (!(Squared(other.GetVelocity())+.5f>=distance) || !ProjectileCollides(p,other)) return;
    const auto from=p.mVariable.mTransform28.position,to=p.mPendingCoords.position;
    const float t=float(std::sqrt(Squared(query.GetClosestPoint1()-from)/Squared(to-from)));
    p.mImpactPosition=to;
    p.mImpactEntity.Set(&other);
    p.mImpactTime=t<1.f ? (t<0?0:t):1.f;
    p.mImpactKind=IMPACT_Projectile;
}

bool TestNearby(Projectile& p,unsigned mask) {
    gpg::fastvector_n<SpatialHit,10> hits;
    auto pos=p.mVariable.mTransform28.position;
    p.mSim->mOccupancy->QuerySphere({pos,1},mask,hits);
    for (const auto& contact:hits) {
        auto* e=contact.entity;
        // The small-motion branch compares the unit conversion even
        // with no launcher, so non-unit candidates can compare equal.
        if (static_cast<Entity*>(e->AsUnit())==p.Launcher() || e==&p || !(p.mImpactTime<0)) continue;
        if (!ProjectileCollides(p,*e)) continue;
        p.mImpactTime=0;
        p.mImpactPosition=pos;
        p.mImpactEntity.Set(e);
        p.mImpactKind=ClassifyImpact(*p.mSim,pos,e);
        return true;
    }
    return false;
}

void TestLine(Projectile& p,unsigned mask,Entity* target,float length) {
    p.mImpactEntity.Set(nullptr);
    auto* army=p.mArmy;
    const auto from=p.mVariable.mTransform28.position,to=p.mPendingCoords.position;
    const auto margin=(to-from)*.1f;
    gpg::fastvector_n<SpatialSegmentHit,10> hits;
    p.mSim->mOccupancy->QuerySegment(from-margin,to+margin,mask,hits);
    for (const auto& contact:hits) {
        auto* e=contact.entity;
        if (auto* previous=p.mImpactEntity.Get()) {
            // Once accepted, only the unit's own shield may displace it.
            if (!previous->AsUnit() || !dynamic_cast<Shield*>(e) || e->mParent.Get()!=previous) continue;
        }
        if (e!=target) {
            if (p.Launcher() && static_cast<Entity*>(e->AsUnit())==p.Launcher()) continue;
            if (e==&p) continue;
            if (!p.mCollideFriendly && army && e->mVariable.mLayer==LAYER_Air &&
                army->IsAlly(e->ArmyIndex())) continue;
        }
        if (!(p.mImpactTime<0 || contact.distance<p.mImpactTime*length)) continue;
        if (!ProjectileCollides(p,*e)) continue;
        p.mImpactTime=contact.distance/length;
        p.mImpactPosition=contact.position;
        p.mImpactEntity.Set(e);
        p.mImpactKind=ClassifyImpact(*p.mSim,from,e);
    }
}

void TestAltitude(Projectile& p,const STIMap& map,float water,Vec delta) {
    const auto to=p.mPendingCoords.position,from=p.mVariable.mTransform28.position;
    const float terrain=float(map.Heights().View().Sample(to.x,to.z));
    const float height=to.y-(terrain<water ? water:terrain);
    const float upper=p.mAttributes.DetonateAboveHeight(),lower=p.mAttributes.DetonateBelowHeight();
    float threshold;
    if (lower>0 && lower>height && delta.y<0) threshold=lower;
    else if (upper>0 && height>upper && delta.y>0) threshold=upper;
    else return;
    // The trigger height accounts for water. Contact interpolation
    // deliberately uses the underlying terrain instead.
    float t=(threshold+terrain-from.y)/(to.y-from.y);
    if (!(t<1)) t=1;
    if (t<.1f) t=.1f;
    p.mImpactTime=t;
    p.mImpactPosition=from+delta*t;
    p.mImpactKind=IMPACT_Air;
}
} // namespace

void CheckProjectileCollision(Projectile& p) {
    auto from=p.mVariable.mTransform28.position,to=p.mPendingCoords.position;
    auto line=Segment::Between(from,to);
    float length=line.extent*2;
    const auto& map=*p.mSim->mMap;
    const float water=map.WaterElevation();
    if (p.mCollideSurface) TestSurface(p,map,line,length,water);
    if (p.mCollideEntity) {
        auto* target=p.mTarget.Resolve();
        const unsigned mask=p.mCollideProjectile ? 0xd00:0x900;
        if (target && target->AsProjectile() && (!target->mSpatial || !target->mSpatial->collision)) {
            TestUnshapedTarget(p,*target,line);
            return;
        }
        if (p.mSim->mOccupancy) {
            if (length>=.01f) TestLine(p,mask,target,length);
            else if (TestNearby(p,mask)) return;
        }
    }
    TestAltitude(p,map,water,to-from);
}
} // namespace Moho
