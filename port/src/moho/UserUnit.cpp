#include "UserUnit.h"
#include "BlueprintType.h"
#include "GameRules.h"
#include "UnitBlueprint.h"
#include "UserResearch.h"
#include <stdexcept>

namespace Moho {
namespace {
void DescribeUnit(BlueprintType<UserUnit>& type) {                             // 0xab55f0
    UserUnit sample;
    auto offset=[&](const void* base) {
        return int(reinterpret_cast<std::uintptr_t>(base)-reinterpret_cast<std::uintptr_t>(&sample));
    };
    auto* script=gpg::RTYPE_Of<CScriptObject>();
    auto* unit=gpg::RTYPE_Of<IUnit>();
    type.AddBase({script->GetName(),script,offset(static_cast<CScriptObject*>(&sample))}); // 0xabe250
    type.AddBase({unit->GetName(),unit,offset(static_cast<IUnit*>(&sample))}); // 0xabe2b0
}
} // namespace

void UserUnit::RegisterReflection() {
    CScriptObject::RegisterReflection();
    IUNIT_RegisterReflection();
    static BlueprintType<UserUnit> type("UserUnit",".?AVUserUnit@Moho@@",DescribeUnit);
}

bool UserUnit::HasState(int index) const {
    auto bit=static_cast<unsigned char>(index);
    return bit<64 && (std::uint64_t(mUnitVariable.mUnknown20)&(std::uint64_t(1)<<bit));
}

bool UserUnit::IsSelectable(const RRuleGameRules* rules) const {
    auto movement=unsigned(mUnitVariable.mMovement);
    if (mUnitVariable.mFlags68[2] && movement>=1 && movement<=9 && !HasCategory(rules,"POD"))
        return false;
    return !HasState(UNITSTATE_UnSelectable) && HasCategory(rules,"SELECTABLE") && !mDead;
}

bool UserEntity::HasCategory(const RRuleGameRules* rules,const char* name) const {
    if (!rules || !mBlueprint) return false;
    return rules->LookupCategory(name).mSet.Contains(unsigned(mBlueprint->mBlueprintOrdinal));
}

// Queue allocations in the UI unit constructor, 0xab58f0..0xab5b9f.
// A stationary parallel builder has the second queue too.
void UserUnit::InitializeQueues(UserCommandDB& db,const RRuleGameRules& rules,UserArmy* owner) {
    mQueue=std::make_unique<UserCommandQueue>(*this,db);
    const bool factory=HasCategory(&rules,"FACTORY");
    mFactoryQueue=factory?std::make_unique<UserCommandQueue>(*this,db):nullptr;
    mIdleFactoryType=factory && HasCategory(&rules,"STRUCTURE");
    mIdleExperimentalType=factory && HasCategory(&rules,"EXPERIMENTAL");
    mAlternateQueue=HasCategory(&rules,"PARALLELBUILDER")?std::make_unique<UserCommandQueue>(*this,db):nullptr;
    if (owner && QuickSelectPriority()>0) {                                     // 0xab5b9f
        owner->AddQuickSelect(this);
        mIdleEngineerType=false;
        return;
    }
    mIdleEngineerType=HasCategory(&rules,"ENGINEER") && !HasCategory(&rules,"COMMAND") &&
                      !HasCategory(&rules,"SCOUT") && !HasCategory(&rules,"UNTARGETABLE");
}

int UserUnit::QuickSelectPriority() const {
    const auto* bp=dynamic_cast<const RUnitBlueprint*>(mBlueprint);
    return bp ? bp->mGeneral.mQuickSelectPriority : 0;
}

void UserUnit::UpdateVision(const UserArmy* owner,VisionDB* db,unsigned focusArmy) {
    // A missing view or disabled vision leaves the existing handle untouched.
    if (!db) return;
    const unsigned radius=mEntityAttributes.mWords[0]&0x7fffffffu;             // 0x68beb0
    if (mVision && !mVision->Get()) mVision.reset();
    if (mUnitConstant.mUnknown0C) {                                          // +0x208
        mVision.reset();
        return;
    }
    if (radius && !mVision) mVision=db->Create({},{});
    if (mVision)
        mVision->Update({mVisionFrom.x,mVisionFrom.z},{mPosition.x,mPosition.z},
                        float(radius),owner && owner->IsAlly(focusArmy));
}

void UserUnit::Advance(unsigned beat,UserArmy* owner,VisionDB* vision,unsigned focusArmy) {
    if (!mQueue) throw std::logic_error("UI unit queues are uninitialized");
    mQueue->Advance(beat);
    if (mFactoryQueue) mFactoryQueue->Advance(beat);
    if (mAlternateQueue) mAlternateQueue->Advance(beat);
    if (mBeingBuilt) return;

    if (mDead) {
        if (owner) {
            if (QuickSelectPriority()>0) owner->RemoveQuickSelect(this);
            else if (mIdle) {
                if (mIdleFactoryType) owner->SetIdleFactory(*this,false);
                if (mIdleExperimentalType) owner->SetIdleExperimental(*this,false);
                if (mIdleEngineerType) owner->SetIdleEngineer(*this,false);
            }
        }
        if (!mVision) return;
        if (!HasState(UNITSTATE_Resurrectable)) {
            mVision.reset();
            return;
        }
    } else {
        const bool idle=IsQueueIdle();
        if (idle!=mIdle) {
            if (owner) {
                if (mIdleEngineerType) owner->SetIdleEngineer(*this,idle);
                if (mIdleFactoryType) owner->SetIdleFactory(*this,idle);
                if (mIdleExperimentalType) owner->SetIdleExperimental(*this,idle);
            }
            mIdle=idle;
        }
    }
    UpdateVision(owner,vision,focusArmy);
}
} // namespace Moho
