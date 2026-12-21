#include "Unit.h"
#include "UnitCreate.h"
#include "UnitMotion.h"
#include "AiAttacker.h"
#include "AiBuilder.h"
#include "GameRules.h"
#include "NavigationGoal.h"
#include "SimArmy.h"
#include "../gpg/FloatMath.h"
#include "CommandQueue.h"
#include "AniPose.h"
#include "MatrixOps.h"
#include "UnitBlueprint.h"
#include <algorithm>
#include <cmath>

namespace Moho {
Unit::~Unit() {
    ReleaseSpawnedUnit(*this);
    // Reverse sets store raw pointers. Remove this unit while its Entity
    // and IUnit subobjects and target links are still alive.
    if (GuardTarget()) SetGuardTarget(nullptr);
    if (EscortTarget()) SetEscortTarget(nullptr);
}

gpg::Vector3 Unit::GetVelocity() const {
    if (!mUnitMotion || (mVariable.mLayer==LAYER_Air && mUnitVariable.mMovement!=RULEUMT_Jump))
        return Entity::GetVelocity();
    auto v=mUnitMotion->mVelocity;
    return {gpg::LoadX87(v.x),gpg::LoadX87(v.y),gpg::LoadX87(v.z)};
}
void Unit::NotifyRebuilders() const {
    const auto& category=mSim->mRules->LookupCategory("REBUILDER");
    auto units=mArmy->CollectUnits(category);
    for (auto* entity:units.mMembers) {
        auto* unit=static_cast<Unit*>(entity);
        if (!unit || unit->IsDead() || unit->IsDestroyed() || unit->IsBeingBuilt() ||
            !unit->mBuilder || !unit->mCommandQueue) continue;
        // Keep an independent set of weak links while notifying the builder.
        auto commands=unit->mCommandQueue->mCommands;
        for (auto& ref:commands) {
            auto* command=ref.Get();
            if (!command || command->mVariable.mType!=UNITCOMMAND_Guard ||
                command->mConstant.mBlueprint!=GetUnitBlueprint()) continue;
            auto p=command->mTarget.Position(false);
            float dz=p.z-GetPosition().z,dx=p.x-GetPosition().x;
            if (std::sqrt(double(dz*dz+dx*dx))<.001f) {
                unit->mBuilder->SetSite(FootprintCell(*GetFootprint(),GetPosition()),GetUnitBlueprint());
                break;
            }
        }
    }
}

void Unit::DisableAllAbilities() {
    auto& abilities=mUnitVariable.mAbilities;
    for (std::size_t i=0;i<abilities.size();++i) abilities[i].SetEnabled(false);
}

unsigned Unit::WeaponCount() const { return mAttacker ? mAttacker->WeaponCount():0; }

UnitWeapon* Unit::WeaponAt(unsigned index) const {
    return mAttacker ? mAttacker->WeaponAt(index):nullptr;
}

UnitWeapon* Unit::WeaponByLabel(const std::string& label) const {
    return mAttacker ? mAttacker->WeaponByLabel(label):nullptr;
}

void Unit::AddGuard(Unit* guard) {
    if (guard) mGuards.Insert(guard);
    mGuardFormation.reset();
}
void Unit::RemoveGuard(Unit* guard) {
    if (guard) mGuards.Erase(guard);
    mGuardFormation.reset();
}
void Unit::SetGuardTarget(Unit* target) {
    if (auto* old=GuardTarget()) old->RemoveGuard(this);
    mGuardTarget.Set(target);
    if (auto* next=GuardTarget()) next->AddGuard(this);
    mUnknown9B2=true;
}
void Unit::AddEscort(Unit* escort) {
    if (escort) mEscorts.Insert(escort);
}
void Unit::RemoveEscort(Unit* escort) {
    if (escort) mEscorts.Erase(escort);
}
void Unit::SetEscortTarget(Unit* target) {
    if (auto* old=EscortTarget()) old->RemoveEscort(this);
    mEscortTarget.Set(target);
    if (auto* next=EscortTarget()) next->AddEscort(this);
    mUnknown9B2=true;
}
Unit* Unit::FirstCommandUnit() const {
    auto* command=mCommandQueue ? mCommandQueue->Front() : nullptr;
    return command ? command->mUnit.Get() : nullptr;
}

RUnitBlueprint* Unit::GetUnitBlueprint() const {
    return static_cast<RUnitBlueprint*>(mConstant.mBlueprint);
}

bool Unit::HasState(int index) const {
    // The x86 64-bit shift helper compares the low byte against 64.
    auto n=static_cast<unsigned char>(index);
    return n<64 && (std::uint64_t(mUnitVariable.mUnknown20)&(std::uint64_t(1)<<n));
}

bool Unit::SelectTargetBone(int& index) const {
    auto* bp=GetUnitBlueprint();
    auto count=bp ? unsigned(bp->mAI.mTargetBones.size()) : 0;
    index=count && mSim && mSim->mRandom ? int(mSim->mRandom->mTwister.Integer(0,count)) : -1;
    return true;
}

namespace {
const VTransform* BonePose(CAniPose* pose,int bone) {
    if (!pose || bone<0 || bone>=pose->SourceCount()) return nullptr;
    auto* entry=pose->Bone(bone);
    return entry ? &entry->World() : &pose->mTransform;
}
VTransform CenterPose(const RUnitBlueprint* bp,int bone) {
    VTransform local{{1,0,0,0},{}};
    if (bone==-1 && bp) local.position.y=bp->mSizeY*.5f;
    return local;
}
} // namespace

VTransform Unit::LocalPose(int bone) const {
    auto* world=BonePose(CurrentPose(),bone);
    if (!world) return CenterPose(GetUnitBlueprint(),bone);
    return VTransform::Load(draw::Compose(CurrentPose()->mTransform.Inverse(),VTransform::Load(*world)));
}

VTransform Unit::WorldPose(int bone) const {
    if (auto* world=BonePose(CurrentPose(),bone)) return VTransform::Load(*world);
    return draw::Compose(CenterPose(GetUnitBlueprint(),bone),mPendingCoords);
}

gpg::Vector3 Unit::TargetPosition(int index) const {
    int bone=-1;
    if (auto* bp=GetUnitBlueprint(); bp && index>=0 && !bp->mAI.mTargetBones.empty()) {
        const auto& names=bp->mAI.mTargetBones;
        auto i=std::min<std::size_t>(index,names.size()-1);
        bone=FindBone(names[i].c_str());
    }
    return VTransform::Load(WorldPose(bone)).position;
}
} // namespace Moho
