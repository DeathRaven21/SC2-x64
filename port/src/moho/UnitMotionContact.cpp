#include "UnitMotion.h"
#include "EntityHull.h"
#include "GroundContacts.h"
#include "../gpg/FloatMath.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <algorithm>

namespace Moho {
namespace {
using Vec=gpg::Vector3;

GroundContact LoadContact(const GroundContact& value) {
    using gpg::LoadX87;
    const auto& v=value.point;
    return {{LoadX87(v.x),LoadX87(v.y),LoadX87(v.z)},LoadX87(value.height)};
}

GroundContact* Copy(const GroundContact* first,const GroundContact* last,      // 0x7bbbb0
                    GroundContact* dest) {
    while (first!=last) *dest++=LoadContact(*first++);
    return dest;
}

void CopyBack(const GroundContact* first,const GroundContact* last,
              GroundContact* end) {                                           // 0x7bbce0, 0x7bbd40
    while (last!=first) *--end=LoadContact(*--last);
}

Vec WorldPoint(const gpg::Matrix4& transform,Vec v) {
    auto& r=transform.row;
    auto at=[&](int i) {
        return v.z*r[2][i]+v.y*r[1][i]+v.x*r[0][i]+r[3][i];
    };
    return {at(0),at(1),at(2)};
}
} // namespace

void GroundContacts::InsertRange(GroundContact* pos,const GroundContact* first,
                                 const GroundContact* last) {
    auto n=last-first;
    auto required=size()+n;
    if (required>capacity()) {
        GrowInsert(std::max(required,2*capacity()),pos,first,last);           // 0x7bbb30
        Copy(mStart,mEnd,mStart);
        return;
    }
    // Preserve the order of copies when the input aliases live records.
    auto* old=mEnd;
    auto tail=old-pos;
    if (n>tail) {
        auto* split=first+tail;
        mEnd=Copy(split,last,old);
        mEnd=Copy(pos,old,mEnd);
        CopyBack(first,split,old);
    } else {
        mEnd=Copy(old-n,old,old);
        CopyBack(pos,old-n,old);
        CopyBack(first,last,pos+n);
    }
}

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
    EntityHull samples;
    samples.Sample(*mUnit);
    auto transform=body.GetTransform().ToMatrix();
    GroundContacts contacts;
    bool submerged=false;
    for (unsigned i=0;i<samples.size();++i) {
        auto point=WorldPoint(transform,samples[i].center);
        float terrain=float(map.TerrainHeight(point.x,point.z));
        // Radius and collision offset affect the initial test only. The
        // impulse calculation receives the unadjusted terrain height.
        if (terrain+samples[i].radius-bp.mPhysics.mGroundCollisionOffset>=point.y)
            contacts.Append({point,terrain});
        if (!bp.mAir.mFlyInWater && water>=point.y) submerged=true;
    }
    if (!contacts.empty()) body.ResolveGroundContacts(contacts.begin(),unsigned(contacts.size()));
    return !contacts.empty() || submerged;
}
} // namespace Moho