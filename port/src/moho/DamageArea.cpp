#include "Damage.h"
#include "BuildOccupancy.h"
#include "Entity.h"
#include "EntitySpatial.h"
#include "SimArmy.h"
#include "GameRules.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <list>

namespace Moho {
void RegisterShield(Sim& sim,Entity* shield) { sim.mShields.push_back(shield); }
void UnregisterShield(Sim& sim,Entity* shield) { sim.mShields.remove(shield); }

namespace {
const CColPrimitiveBase* Shape(const Entity* entity) {
    return entity && entity->mSpatial ? entity->mSpatial->collision.get() : nullptr;
}
} // namespace

void BuildOccupancy::QueryRing(const gpg::Vector3& center,float inner,float outer,Hits& hits) const {
    gpg::Sphere large{center,outer},small{center,inner};
    gpg::fastvector_n<Entity*,20> candidates;
    QueryBox(draw::Enclose(large),0xf00,candidates);
    hits.ResetStorage();
    float depth=0;
    for (auto* entity:candidates) {
        auto* shape=Shape(entity);
        if (!shape || shape->IntersectSphere(small,depth) || !shape->IntersectSphere(large,depth)) continue;
        SpatialHit hit{0,entity,depth};
        hits.InsertRange(hits.end(),&hit,&hit+1);
    }
}

namespace {
struct ShieldContact {
    Entity* shield;
    float amount;
    bool Covers(const Entity& target) const {                                 // 0x864460
        auto* collision=Shape(shield);
        return collision && collision->Contains(target.mVariable.mTransform28.position);
    }
};
using Contacts=std::list<ShieldContact>;

bool Allied(Entity* from,Entity* to) {
    return from && from->mArmy && from->mArmy->IsAlly(to && to->mArmy ? to->mArmy->mConstant.mIndex : ~0u);
}
Contacts Shields(Sim& sim,const CDamage& damage) {                            // 0x864530
    // A callback may add or remove shields. The simulation defers entity
    // deletion through the end of the update that owns this snapshot.
    auto snapshot=sim.mShields;
    Contacts contacts;
    for (auto* shield:snapshot) {
        auto* shape=Shape(shield);
        if (!shape) continue;
        auto* instigator=damage.mInstigator.Get();
        // Shield filtering uses the shield's alliance, ordinary splash
        // filtering below uses the instigator's alliance.
        if (!damage.mDamageFriendly && instigator && Allied(shield,instigator)) continue;
        if (auto* sphere=shape->GetSphere()) {
            if (draw::Length(damage.mOrigin-sphere->center)<=sphere->radius-.1f) continue; // 0xda6220
        }
        float depth=0;
        if (!shape->IntersectSphere({damage.mOrigin,damage.mMinMaxRadius.mMin},depth)) {
            if (damage.mMethod!=CDamage::RING_EFFECT ||
                !shape->IntersectSphere({damage.mOrigin,damage.mMinMaxRadius.mMax},depth)) continue;
        }
        if (damage.mAmount>0) {
            float absorbed=damage.Absorption(*shield);
            if (absorbed>0) contacts.push_back({shield,absorbed});
        } else {
            // At 0x864724 only the pointer is initialized. Force queries use
            // containment alone. Define the uninitialized float as zero to
            // avoid charging arbitrary stack data to a nonpositive splash.
            contacts.push_back({shield,0});
        }
    }
    return contacts;
}

float Remaining(const Contacts& shields,const Entity& target,float amount) { // 0x8644d0
    for (auto& hit:shields) if (hit.Covers(target)) amount-=hit.amount;
    return amount;
}
bool ApplyTo(Sim& sim,const CDamage& source,Entity& target,float amount) {
    CDamage hit(source);
    hit.mAmount=amount;
    hit.mVector=target.mVariable.mTransform28.position-source.mOrigin;
    hit.mTarget.Set(&target);
    return hit.Deal(sim);
}
} // namespace

int CDamage::Apply(Sim& sim) const {
    if (mMethod==SINGLE_TARGET) {
        auto* target=mTarget.Get();
        return target && !target->mVariable.mUnknown115 && Deal(sim);
    }
    if (mMethod!=AREA_EFFECT && mMethod!=RING_EFFECT) return 0;
    auto contacts=Shields(sim,*this);
    gpg::fastvector_n<SpatialHit,50> hits;
    if (sim.mOccupancy) {
        if (mMethod==AREA_EFFECT)                                            // 0x864b50
            sim.mOccupancy->QuerySphere({mOrigin,mMinMaxRadius.mMin},0xf00,hits);
        else                                                                  // 0x865040
            sim.mOccupancy->QueryRing(mOrigin,mMinMaxRadius.mMin,mMinMaxRadius.mMax,hits);
    }
    int count=0;
    for (auto& hit:hits) {
        auto* entity=hit.entity;
        if (!entity || (!mDamageFriendly && Allied(mInstigator.Get(),entity))) continue;
        if (entity->HasCategory("NOSPLASHDAMAGE")) continue;
        float amount=Remaining(contacts,*entity,gpg::LoadX87(mAmount));
        if (!(amount<=0)) count+=ApplyTo(sim,*this,*entity,amount);
    }
    // Only a filled area also delivers the absorbed hits to the shields.
    if (mMethod==AREA_EFFECT)
        for (auto& hit:contacts) count+=ApplyTo(sim,*this,*hit.shield,hit.amount);
    return count;
}

int CDamage::Force(Sim& sim) const {                                         // 0x865410
    auto contacts=Shields(sim,*this);
    if (!sim.mRules || !sim.mOccupancy) return 0;
    const auto& category=sim.mRules->LookupCategory(mType.c_str());
    gpg::fastvector_n<SpatialHit,100> hits;
    float radius=mMinMaxRadius.mMin;
    sim.mOccupancy->QuerySphere({mOrigin,radius},0x100,hits);

    int count=0;
    for (auto& hit:hits) {
        auto* unit=hit.entity ? hit.entity->AsUnit():nullptr;
        if (!unit || unit->IsDead() || !unit->mUnitMotion) continue;
        auto* bp=unit->GetUnitBlueprint();
        if (!bp || !category.mSet.Contains(bp->mBlueprintOrdinal)) continue;
        if (!mDamageFriendly && Allied(mInstigator.Get(),unit)) continue;
        auto covers=[&](const ShieldContact& contact) { return contact.Covers(*unit); };
        if (std::any_of(contacts.begin(),contacts.end(),covers)) continue;       // 0x864480

        auto dir=unit->GetPosition()-mOrigin;
        float distance=float(draw::Sqrt(dir.z*dir.z+dir.x*dir.x));
        dir.y=radius-distance;
        draw::Normalize(dir);
        float amount=(1.f-distance/radius*.25f)*mAmount;
        unit->mUnitMotion->ApplyImpulse(dir*amount,true,std::numeric_limits<float>::max());
        ++count;
    }
    return count;
}
} // namespace Moho
