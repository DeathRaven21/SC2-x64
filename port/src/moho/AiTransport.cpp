#include "AiTransportImpl.h"
#include "EntityDB.h"
#include "EntityRuntime.h"
#include "EntityScript.h"
#include "GameRules.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <cstring>

namespace Moho {
std::unique_ptr<IAiTransport> CreateAiTransport(Unit& u) {
    return std::make_unique<CAiTransportImpl>(u);
}

CAiTransportImpl::CAiTransportImpl(Unit& unit):mUnit(&unit) {
    InitBones();
    bool air=unit.HasCategory("AIRSTAGINGPLATFORM");
    bool pod=unit.HasCategory("PODSTAGINGPLATFORM");
    mStaging=air || pod;
    mTeleporter=unit.HasCategory("TELEPORTATION");
    mTerminus=unit.HasCategory("TELEPORTATIONTERMINUS");
    if (auto* db=unit.mSim->mEntities) {
        for (auto* set:{&mPending,&mWaiting,&mStored,&mPickup})
            set->MoveToTailOf(&db->mEntitySets);
    }
    SetStorageSlots(unit.GetUnitBlueprint()->mTransport.mStorageSlots);
}

UnitSet CAiTransportImpl::Pending() const {
    auto result=mPending;
    if (WaitingFormation()) {
        for (auto* e:mWaiting.mMembers) {
            auto* unit=e?e->AsUnit():nullptr;
            if (unit && !unit->IsDead()) result.Insert(unit);
        }
    }
    return result;
}

void CAiTransportImpl::ClearWaiting() {
    mWaitingFormation.reset();
    mBorrowedFormation=nullptr;
    mWaiting.mMembers.ResetStorage();
}

CAiTransportImpl::~CAiTransportImpl() {
    DestroyBeacon();
    ClearWaiting();
    for (auto* e:mStored.mMembers) {
        auto* u=e?e->AsUnit():nullptr;
        if (u && !u->IsDead() && !u->IsDestroyed()) {
            CallEntityMethod(*u,"DestroyedOnTransport");
            MarkDestroyed(*u);
        }
    }
}

void CAiTransportImpl::InitBones() {
    if (!mUnit->mActor) return;
    auto& bp=mUnit->GetUnitBlueprint()->mTransport;
    auto* pose=mUnit->CurrentPose();
    auto* skeleton=pose?pose->Skeleton():nullptr;
    auto bone=[&](int i) { return Bone{i,mUnit->LocalPose(i).position}; };
    auto resolve=[&](const std::vector<std::string>& names) {
        Bones points;
        if (skeleton) {
            for (const auto& name:names) {
                int i=skeleton->FindBone(name.c_str());
                if (i>=0) points.push_back(bone(i));
            }
        }
        return points;
    };
    for (const auto& group:bp.mTransportBoneSets)
        mBones.emplace(group.mTransportType,resolve(group.mBones));
    mLanding=resolve(bp.mLandingBones);
    if (mLanding.empty()) mLanding.push_back(bone(0));
    mLaunching=resolve(bp.mLaunchingBones);
    if (mLaunching.empty()) mLaunching.push_back(bone(0));
}

CAiTransportImpl::Bones CAiTransportImpl::AttachmentPoints(const std::string& type) const {
    auto it=mBones.find(type);
    return it==mBones.end()?Bones{}:it->second;
}

UnitSet CAiTransportImpl::GetCargo(bool excludeStored) {
    UnitSet result;
    for (const auto& ref:mUnit->mAttachedEntities) {
        auto* e=ref.Get();
        auto* u=e?e->AsUnit():nullptr;
        if (!u || u->HasCategory("UPGRADE") || u->HasState(31)) continue;
        if (!excludeStored || !Contains(u)) result.Insert(u);
    }
    return result;
}

bool CAiTransportImpl::Contains(Unit* unit) const {
    if (!unit) return false;
    const auto& entries=mStored.mMembers;
    auto* it=std::lower_bound(entries.begin(),entries.end(),unit,EntitySetBase::Before);
    return it!=entries.end() && *it==unit;
}

bool CAiTransportImpl::CanLoadUnit(Unit* unit) {
    if (!unit || !unit->HasUnitMotion() || mStaging!=unit->mUnknown9AF) return false;
    auto& cargo=unit->GetUnitBlueprint()->mTransport;
    if (mTeleporter && cargo.mTeleportTime>=0) return true;
    if (unit->HasCategory("COMMAND") && !mUnit->HasCategory("CANTRANSPORTCOMMANDER")) return false;
    auto& bp=mUnit->GetUnitBlueprint()->mTransport;
    if (cargo.mStorageSize>=0 && bp.mStorageSlots>0) return true;
    // A missing named bone disqualifies that group even if some of its
    // other points could be used by the blueprint-only query.
    auto found=mBones.find(cargo.mAttachType);
    if (found==mBones.end()) return false;
    for (const auto& group:bp.mTransportBoneSets)
        if (!std::strcmp(group.mTransportType.c_str(),cargo.mAttachType.c_str()))
            return found->second.size()>=group.mBones.size();
    return false;
}

bool CAiTransportImpl::Compatible(const RUnitBlueprint& bp) const {
    bool air=bp.mTransport.mAirClass;
    if (mStaging && !air) return false;
    auto& cat=mUnit->mSim->mRules->LookupCategory("TRANSPORTATION");
    return mStaging || !air || cat.mSet.Contains(unsigned(bp.mBlueprintOrdinal));
}

bool CAiTransportImpl::CanLoad(const RUnitBlueprint* bp) const {
    if (!bp || !Compatible(*bp)) return false;
    for (auto& bone:AttachmentPoints(bp->mTransport.mAttachType)) {
        auto occupied=[&](const Attachment& other){ return other.index==bone.index; };
        if (std::none_of(mAttached.begin(),mAttached.end(),occupied)) return true;
    }
    return false;
}

void CAiTransportImpl::ResetPickup() {
    mPickup.mMembers.ResetStorage();
    mReserved=0;
    mLandingIndex=mLaunchIndex=0;
    mPickupDelay=0;
}

int CAiTransportImpl::FreeSlots() const {
    return int(unsigned(mSlots)-unsigned(mReserved)-unsigned(mUsed));
}

void CAiTransportImpl::SetStorageSlots(int count) {
    mSlots=count;
    mUnit->GetAttributes().mUnknownA4=count;
}
} // namespace Moho
