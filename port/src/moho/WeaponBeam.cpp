#include "WeaponBeam.h"
#include "SharedRandom.h"
#include "SimPrecision.h"
#include "CollisionBeam.h"
#include "AiAttackerImpl.h"
#include "BuildOccupancy.h"
#include "EntityScript.h"
#include "LuaCallObserver.h"
#include "ProjectileImpact.h"
#include "Shield.h"
#include "SimArmy.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitWeapon.h"
#include "WeaponBlueprint.h"
#include <algorithm>
#include <cmath>
#include <limits>
extern "C" {
#include <lua.h>
}

namespace Moho {

std::vector<BeamHit>::iterator InsertBeamHit(std::vector<BeamHit>& hits,std::size_t index,
                                             const BeamHit& source) {
    // A hit owns two links. On reallocation the inserted record links
    // first, then the prefix and suffix in order, before the old links
    // are released. The original 0x58-byte stride limits the count.
    return InsertWeakRecords<0x2e8ba2eu>(hits,index,1,source);
}

namespace {
using Vec=gpg::Vector3;

void Append(std::vector<BeamHit>& hits,const BeamHit& source) {               // 0x7e6790
    if (hits.size()!=hits.capacity()) hits.push_back(source);
    else InsertBeamHit(hits,hits.size(),source);
}

bool Accepts(Entity& e,UnitWeapon& w) {                                        // 0x7e85f0
    ScopedWeakPtr<Entity> live(&e);
    auto method=e.Get("OnCollisionCheckWeapon");
    auto* L=method.State();
    if (!L || !live.Get()) return false;
    const int top=lua_gettop(L);
    bool result=false;
    if (method.Push() && lua_toboolean(L,-1) && e.Table().Push()) {
        if (!w.Table().PushArgument(L).IsPresent()) lua_pushnil(L);
        if (!LuaCallback(L,2,1,"OnCollisionCheckWeapon")) result=lua_toboolean(L,-1)!=0;
    }
    lua_settop(L,top);
    return result && live.Get();
}

// The PC partition's exchange helper (0x7dfd50) copies EAX to ECX,
// then reads the overwritten ECX record back to EAX. This duplicates a
// hit, including its entity. A real swap changes which unit gets hit
// when volumes overlap or traversal order differs from distance order.
void Order(SpatialSegmentHit* p,int left,int right) {                          // 0x7dfe00
    while (right-left>1) {
        auto pivot=p[left].distance;
        int lo=left+1,hi=right;
        while (lo<hi) {
            if (pivot>=p[lo].distance) ++lo;
            else p[lo]=p[--hi];
        }
        p[lo-1]=p[left];
        // Bound host recursion by handling the shorter partition first.
        if (lo-1-left<right-lo) {
            Order(p,left,lo-1);
            left=lo;
        } else {
            Order(p,lo,right);
            right=lo-1;
        }
    }
}
bool Keep(Entity& e,UnitWeapon& w) {                                         // 0x7dfe90
    if (!Accepts(e,w)) return false;
    auto* u=w.mUnit;
    auto* other=e.AsUnit();
    if (!w.mBlueprint->mCollideFriendly && u && u->mArmy) {
        if (other && other->mVariable.mLayer==LAYER_Air && !u->mArmy->IsEnemy(e.ArmyIndex()))
            return false;
        if (e.AsProjectile() && !u->mArmy->IsEnemy(e.ArmyIndex())) return false;
    }
    return other!=u;
}

void Land(BeamHit& hit,Vec point,const SurfaceContact& ground) {
    hit.entity.Set(nullptr);
    hit.position=point;
    hit.length=ground.time;
    if (ground.kind==SurfaceContact::Plane) hit.kind=IMPACT_Water;
    else if (ground.kind==SurfaceContact::Terrain) hit.kind=IMPACT_Terrain;
}
void Classify(BeamHit& hit,const Sim& sim,Vec end) {
    if (hit.kind!=IMPACT_Invalid) return;
    if (HasCoordinates(hit.position)) hit.kind=ClassifyImpact(sim,hit.position,hit.entity.Get());
    else {
        hit.position=end;
        hit.kind=IMPACT_Air;
    }
}
} // namespace

void TraceWeaponBeam(UnitWeapon& w,std::vector<BeamHit>& hits,Vec origin,Vec direction,float spread) {
    if (!w.mSim || !w.mSim->mMap || !w.mBlueprint) return;
    auto& sim=*w.mSim;
    auto& bp=*w.mBlueprint;
    const float radius=bp.mMaximumBeamLength>0?bp.mMaximumBeamLength:w.mAttributes.mMaxRadius;
    const Vec horizontal=origin-(origin+direction*radius);
    const double groundRange=std::sqrt(double(horizontal.x*horizontal.x+horizontal.z*horizontal.z));
    const float scale=groundRange>.001f?std::min(radius/float(groundRange),5.f):1.f;
    const float length=radius*scale;
    Vec end=origin+direction*length;
    if (spread>0 && sim.mRandom) {
        // Z consumes the first random number. The second is X. The
        // unnormalized endpoint is also the end of the entity query.
        auto jitter=[&] {
            auto& rng=sim.mRandom->mTwister;
            if (SimPrecision::Single()) return float(RandomRange(rng,-spread,spread));
            return float(rng.Unit()*(2.*spread)-spread);
        };
        end.z+=jitter();
        end.x+=jitter();
        direction=(end-origin)*.5f;
        draw::Normalize(direction);
    }
    float extent=length*.5f;
    Vec center=origin+(direction*length)*.5f;
    gpg::fastvector_n<SpatialSegmentHit,50> candidates;                     // 0x7e6740/0x7e6760
    if (sim.mOccupancy) sim.mOccupancy->QuerySegment(origin,end,0xd00,candidates);
    for (auto* it=candidates.begin();it!=candidates.end();) {
        if (it->entity && Keep(*it->entity,w)) ++it;
        else candidates.EraseRange(it,it+1);                                 // 0x7e6700/0x7e9a10
    }
    int count=int(candidates.size());
    Order(candidates.begin(),0,count);

    SurfaceContact ground{std::numeric_limits<float>::quiet_NaN(),0,0};
    Vec point=sim.mMap->TraceTerrain({center-direction*extent,direction,0,2.f*extent},&ground);
    bool onMap=HasCoordinates(point);
    for (int i=0;i<count;++i) {
        auto& c=candidates.begin()[i];
        auto* e=c.entity;
        auto* shield=dynamic_cast<Shield*>(e);
        BeamHit hit;
        hit.target=w.mTarget;
        hit.segment={center,direction,extent};
        hit.entity.Set(e);
        hit.position=c.position;
        auto d=origin-((e->mConstant.mEntity.value>>28)==4 || e->AsUnit()?
                      c.position:e->mVariable.mTransform28.position);
        hit.length=float(draw::Sqrt(d.z*d.z+d.y*d.y+d.x*d.x));
        if (onMap && hit.length>ground.time) Land(hit,point,ground);
        if (hits.empty()) Classify(hit,sim,end);
        Append(hits,hit);
        if (!bp.mBeamPenetrates || (shield && shield->mDamageAbsorb<=0)) break;
    }
    // Repeated rays append to a single vector. The original only adds
    // a terrain or sky fallback if no ray so far generated a contact.
    if (hits.empty()) {
        BeamHit hit;
        hit.target=w.mTarget;
        hit.segment={center,direction,extent};
        hit.length=radius;
        if (onMap) Land(hit,point,ground);
        else {
            hit.position=end;
            hit.kind=IMPACT_Air;
        }
        Append(hits,hit);
    }
}

void CollisionBeam::CheckCollision() {
    auto* weapon=mWeapon.Get();
    if (!weapon || !weapon->mUnit) return;
    auto pose=weapon->mUnit->WorldPose(mParentBone);
    auto [w,x,y,z]=pose.rotation;
    Vec forward{(z*x+y*w)*2.f,(z*y-x*w)*2.f,1.f-(y*y+x*x)*2.f};
    std::vector<BeamHit> impacts;
    for (int i=0;i<mHitsPerCheck;++i)
        TraceWeaponBeam(*weapon,impacts,pose.position,forward,float(mSpread));
    for (auto& item:impacts) {
        auto* e=item.entity.Get();
        bool direct=DirectHit(item.target,item.kind,e);
        bool shield=e && (e->mConstant.mEntity.value>>28)==4;
        Notify(static_cast<ECollisionBeamEvent>(direct?0:shield?2:1));
        mLength=item.length;
        if (item.kind==IMPACT_Invalid) continue;
        if (auto* emitter=mEmitter.Get()) emitter->SetParameter(6,mLength);
        e=item.entity.Get();
        CallEntityMethod(*this,"OnImpact",ImpactName(item.kind),e?e->Table():LuaObject{});
    }
}
} // namespace Moho
