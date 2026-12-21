#include "UnitMotion.h"
#include "EntitySpatial.h"
#include "PhysBody.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <algorithm>
#include <array>

namespace Moho {
namespace {
using Vec=gpg::Vector3;

// Local samples of the hull before rotation by the body transform. The
// order of the corners affects the sum of the contact impulses.
unsigned HullSamples(const Entity& entity,std::array<gpg::Sphere,8>& samples) { // 0x761790
    auto* shape=entity.mSpatial ? entity.mSpatial->collision.get():nullptr;
    if (!shape) return 0;
    auto offset=shape->GetOffset();
    if (auto* box=shape->GetBox()) {
        auto lo=offset-box->extent;
        auto hi=offset+box->extent;
        for (unsigned i=0;i<8;++i)
            samples[i]={{i&1?hi.x:lo.x,i&2?hi.y:lo.y,i&4?hi.z:lo.z},0};
        return 8;
    }
    if (auto* sphere=shape->GetSphere()) {
        samples[0]={offset,sphere->radius};
        return 1;
    }
    return 0;
}

Vec WorldPoint(const gpg::Matrix4& transform,Vec v) {
    auto& r=transform.row;
    auto at=[&](int i) {
        return v.z*r[2][i]+v.y*r[1][i]+v.x*r[0][i]+r[3][i];
    };
    return {at(0),at(1),at(2)};
}
} // namespace

void SPhysBody::ResolveGroundContacts(const GroundContact* points,unsigned count) {
    auto spin=AngularVelocity();
    Vec linear{},angular{};
    unsigned descending=0;
    float lift=0;
    for (unsigned i=0;i<count;++i) {
        auto [point,ground]=points[i];
        if (point.y>ground) continue;
        lift=std::max(lift,ground-point.y);
        auto arm=point-mPosition;
        auto speed=mVelocity+draw::Cross(spin,arm);
        if (speed.y>=0) continue;
        linear=linear-speed;
        angular=angular-draw::Cross(arm,speed);
        ++descending;
    }
    if (!descending) return;
    float weight=1.f/float(descending);
    mAngularMomentum=(mAngularMomentum+angular*(mMass*weight*.5f))*.9f;
    mVelocity=(mVelocity+linear*(weight*.5f))*.9f;
    mPosition.y+=lift;
}

bool CUnitMotion::CheckGroundContact() {
    auto& bp=*mUnit->GetUnitBlueprint();
    if (mVerticalOffset>std::max(bp.mSizeX,bp.mSizeZ)*2.f) return false;

    auto& map=*mUnit->mSim->mMap;
    auto& body=mUnit->RequireBody();
    float water=map.WaterElevation();
    std::array<gpg::Sphere,8> samples;
    unsigned n=HullSamples(*mUnit,samples);
    auto transform=body.GetTransform().ToMatrix();
    GroundContact contacts[8];
    unsigned count=0;
    bool submerged=false;
    for (unsigned i=0;i<n;++i) {
        auto point=WorldPoint(transform,samples[i].center);
        float terrain=float(map.TerrainHeight(point.x,point.z));
        // Radius and collision offset affect the initial test only. The
        // impulse calculation receives the unadjusted terrain height.
        if (terrain+samples[i].radius-bp.mPhysics.mGroundCollisionOffset>=point.y)
            contacts[count++]={point,terrain};
        if (!bp.mAir.mFlyInWater && water>=point.y) submerged=true;
    }
    if (count) body.ResolveGroundContacts(contacts,count);
    return count || submerged;
}
} // namespace Moho