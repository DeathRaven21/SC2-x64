#include "AiAttackerImpl.h"
#include "AiReconDB.h"
#include "DrawMath.h"
#include "EntityPointerList.h"
#include "GameRules.h"
#include "ReconBlip.h"
#include "STIMap.h"
#include "SimArmy.h"
#include "UnitBlueprint.h"
#include "WeaponBlueprint.h"
#include <algorithm>
#include <limits>

namespace Moho {
namespace {
struct Best {
    Entity* entity=nullptr;
    float score=std::numeric_limits<float>::infinity();                        // 0x106fdf0
    unsigned priority=9999;
    int range=3;
    bool unique=false,blocked=false;
};

ReconBlip* BlipFor(Entity& e,SimArmy& owner) {
    if (auto* blip=e.AsBlip()) return blip;
    auto* unit=e.AsUnit();
    if (!unit || !owner.GetRecon()) return nullptr;
    return owner.GetRecon()->FindBlip(unit);
}

bool Eligible(Entity& e) {
    bool air=e.mVariable.mLayer==LAYER_Air;
    if (e.mParent.Get() && (air || e.IsBeingBuilt())) return false;
    if (air && e.IsBeingBuilt()) return false;
    return true;
}

bool InBounds(const Entity& e) {
    if (e.mVariable.mLayer==LAYER_Air) return true;
    const auto& a=e.mSim->mMap->PlayableArea();
    const auto p=e.mVariable.mTransform28.position;
    return !(p.x<a.x0 || p.z<a.y0 || p.x>a.x1 || p.z>a.y1);
}

float Score(float distanceSq,bool directional,gpg::Vector3 delta,gpg::Vector3 forward,bool penalize) {
    if (!directional) return penalize ? distanceSq*4:distanceSq;
    auto d=draw::Unit(delta);
    float score=(d.y*forward.y+d.z*forward.z)+d.x*forward.x;
    return penalize ? score+4:score;
}
} // namespace

Entity* CAiAttackerImpl::ChooseTarget(UnitWeapon& w,const Candidates& list,float radius,bool directional) {
    if (list.empty()) return nullptr;
    auto& army=*mUnit->mArmy;
    auto origin=mUnit->GetPosition()+w.mAttributes.mOffset;
    const auto& benign=mUnit->mSim->mRules->LookupCategory("BENIGN");
    auto forward=w.AimForward();
    const auto& bp=*w.mBlueprint;
    const auto& ai=mUnit->GetUnitBlueprint()->mAI.mAttacker;
    auto* primary=bp.mPrefersNonPrimaryWeaponTarget && mPrimary ? mPrimary->mTarget.Resolve():nullptr;
    bool sawPrimary=false;
    std::vector<Entity*> assigned;
    if (bp.mRequiresUniqueTarget || bp.mPrefersUniqueTarget)
        for (auto& other:mWeapons)
            if (other && other.get()!=&w) AppendEntityPointer(assigned,other->mTarget.Resolve());

    Best best;
    for (const auto& candidate:list) {
        auto* e=candidate.Get();
        if (!e || e->mVariable.mUnknown115 || e->mUnknown1A1) continue;
        bool unique=std::find(assigned.begin(),assigned.end(),e)==assigned.end();
        if (!unique && (bp.mRequiresUniqueTarget || (bp.mPrefersUniqueTarget && best.unique))) continue;
        // The original latches this test before checking visibility. It stays
        // set for subsequent candidates, even if this one fails a later test.
        if (primary==e) sawPrimary=true;

        auto* blip=BlipFor(*e,army);
        if (!blip) continue;
        auto position=e->mVariable.mTransform28.position;
        auto delta=origin-position;
        float distanceSq=delta.z*delta.z+delta.x*delta.x;
        if (distanceSq>radius*radius || !army.IsEnemy(e->ArmyIndex()) || !e->mConstant.mBlueprint) continue;
        unsigned ordinal=unsigned(e->mConstant.mBlueprint->mBlueprintOrdinal);
        if (benign.mSet.Contains(ordinal) || !Eligible(*e) || w.IsBlacklisted(e) ||
            IsBeingReclaimedOrCaptured(e) || e->HasFlag(1) || !InBounds(*e) || !w.CanTarget(e)) continue;

        int range=w.RangeCheck(position,&distanceSq);
        if ((range==1 || range==2) && (!mUnit->HasUnitMotion() ||
            (!bp.mAutoInitiateAttackCommand && !bp.mSlavedToBody))) continue;
        bool blocked=ai.mRequireFiringTrajectory && HasCoordinates(w.mAimDirection) &&
                     w.RangeCheck(position)!=3 && !w.ValidateTrajectory(*e);
        if (ai.mNeedUnpack && range!=0) continue;
        float score=Score(distanceSq,directional,delta,forward,range!=0 && !bp.mAutoInitiateAttackCommand);
        bool identified=blip->Flag4(mUnit->ArmyIndex());
        auto* current=w.mTarget.mEntity.Get();
        for (unsigned i=0;i<w.mTargetPriorities.size() && i<=best.priority;++i) {
            if (best.entity && (range>best.range || (!best.blocked && blocked))) break;
            if (!w.mTargetPriorities[i].mSet.Contains(ordinal)) continue;
            unsigned priority=identified ? i:9999;
            bool prefer=bp.mPrefersUniqueTarget && unique && !best.unique;
            if (!prefer && !sawPrimary && best.priority<=priority && (!best.blocked || blocked)) {
                if (current && current==best.entity && best.range==0) continue;
                if (!(best.score>score) && current!=e) continue;
            }
            best={e,score,priority,range,!bp.mPrefersUniqueTarget || unique,blocked};
        }
    }
    if (ai.mRelocateToFire)
        SetRetryTicks(best.blocked && mUnit->HasState(UNITSTATE_Attacking) ? 30:0);
    return best.entity;
}
} // namespace Moho
