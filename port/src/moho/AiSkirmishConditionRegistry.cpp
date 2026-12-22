#include "AiSkirmishConditions.h"
#include "AiConstructionUtility.h"
#include "SkirmishBlueprint.h"
#include "UnitBlueprint.h"
#include "gpg/Log.h"
#include <cstring>
#include <stdexcept>

namespace Moho {
namespace {
bool Equal(const std::string& a,const std::string& b) {
    return std::strcmp(a.c_str(),b.c_str())==0;
}

bool SameQuery(const RAiSkirmishEngineerBlueprint& a,const RAiSkirmishEngineerBlueprint& b,
               const AiConstructionUtility& templates) {
    if (a.mPlatoonBehavior!=b.mPlatoonBehavior) return false;
    auto* left=templates.FindTemplate(a.mUnitToBuild);
    auto* right=templates.FindTemplate(b.mUnitToBuild);
    if (left && right && (left->mFootprint.mSizeX!=right->mFootprint.mSizeX ||
                          left->mFootprint.mSizeZ!=right->mFootprint.mSizeZ)) return false;
    if (a.mBuildLocation!=b.mBuildLocation || a.mBuildRelative!=b.mBuildRelative ||
        a.mNumJumps!=b.mNumJumps || a.mJumpSize!=b.mJumpSize || a.mBufferSize!=b.mBufferSize ||
        a.mThreatType!=b.mThreatType || a.mNumThreatRings!=b.mNumThreatRings ||
        a.mThreatMinimum!=b.mThreatMinimum || a.mThreatMaximum!=b.mThreatMaximum ||
        a.mThreatCheckType!=b.mThreatCheckType || !Equal(a.mCategoryCheck,b.mCategoryCheck) ||
        a.mCategoryCheckRadius!=b.mCategoryCheckRadius || a.mCategoryCheckMinimum!=b.mCategoryCheckMinimum ||
        a.mCategoryCheckMaximum!=b.mCategoryCheckMaximum || a.mAlliance!=b.mAlliance ||
        a.mUnitIdsMaximumCount!=b.mUnitIdsMaximumCount || a.mUnitIdsMinimumCount!=b.mUnitIdsMinimumCount)
        return false;
    // At 0x9288cc both length operands come from the incoming blueprint.
    // Preserve the prefix match, while bounding access to the stored vector.
    if (a.mUnitIds.size()>b.mUnitIds.size()) return false;
    for (unsigned i=0;i<a.mUnitIds.size();++i)
        if (!Equal(a.mUnitIds[i],b.mUnitIds[i])) return false;
    return true;
}

bool Query(ESkirmishConditionType type) {
    return type==SKIRMISHCONDITION_EngineerBlueprintPositionQuery ||
           type==SKIRMISHCONDITION_EngineerBlueprintDefensiveQuery;
}
} // namespace

bool AiSkirmishConditionStatus::Matches(const char* base,const RAiSkirmishCondition& rule,
                                        const RAiSkirmishItemBlueprint& item,
                                        const AiConstructionUtility& templates) const {
    if (mType!=rule.mConditionType) return false;
    auto* incoming=dynamic_cast<const RAiSkirmishEngineerBlueprint*>(&item);
    auto* existing=dynamic_cast<const RAiSkirmishEngineerBlueprint*>(mItem);
    if (mType==SKIRMISHCONDITION_EngineerBlueprintCanAfford) {
        if (!incoming || !existing || !Equal(incoming->mUnitToBuild,existing->mUnitToBuild) ||
            incoming->mSkirmishResourceType!=existing->mSkirmishResourceType) return false;
    } else if (mType==SKIRMISHCONDITION_EngineerBlueprintTestNewFactoryDrainMass ||
               mType==SKIRMISHCONDITION_EngineerBlueprintTestNewFactoryDrainEnergy) {
        if (!incoming || !existing || !Equal(incoming->mUnitToBuild,existing->mUnitToBuild)) return false;
    } else if (Query(mType) && incoming && (!existing || !SameQuery(*incoming,*existing,templates))) {
        return false;
    }
    return mSpec.mConditionBool==rule.mConditionBool && mSpec.mConditionFloat==rule.mConditionFloat &&
           mSpec.mConditionIntegerOne==rule.mConditionIntegerOne &&
           mSpec.mConditionIntegerTwo==rule.mConditionIntegerTwo &&
           Equal(mSpec.mConditionCategoryStringOne,rule.mConditionCategoryStringOne) &&
           Equal(mSpec.mConditionCategoryStringTwo,rule.mConditionCategoryStringTwo) &&
           Equal(mSpec.mConditionStringOne,rule.mConditionStringOne) &&
           Equal(mSpec.mConditionStringTwo,rule.mConditionStringTwo) &&
           std::strcmp(base,mBase.c_str())==0;
}

unsigned AiSkirmishConditions::Add(const RAiSkirmishCondition& rule,const RAiSkirmishItemBlueprint& item,
                                   Evaluator evaluator) {
    return Append("",rule,item,std::move(evaluator));
}

unsigned AiSkirmishConditions::Register(const char* base,const RAiSkirmishCondition& rule,
                                        const RAiSkirmishItemBlueprint& item,const AiConstructionUtility& templates,
                                        Evaluator evaluator) {
    if (!base) throw std::invalid_argument("missing skirmish base name");
    for (unsigned i=0;i<mEntries.size();++i)
        if (mEntries[i]->Matches(base,rule,item,templates)) return i;
    return Append(base,rule,item,std::move(evaluator));
}

unsigned AiSkirmishConditions::Append(const char* base,const RAiSkirmishCondition& rule,
                                      const RAiSkirmishItemBlueprint& item,Evaluator evaluator) {
    if (!mBrain) throw std::logic_error("unbound skirmish condition task");
    auto entry=std::make_unique<AiSkirmishConditionStatus>();
    entry->mSpec=rule;
    entry->mType=rule.mConditionType;
    entry->mBase=base;
    entry->mItem=&item;
    entry->mOnDemand=AiSkirmishConditionStatus::OnDemand(entry->mType);
    entry->mEvaluate=std::move(evaluator);
    if (!entry->mOnDemand) entry->Evaluate(*mBrain,nullptr);
    auto index=unsigned(mEntries.size());
    ReserveConditionSlots(mEntries,1);
    mEntries.push_back(std::move(entry));
    if (!mEntries.back()->mOnDemand) mCached.push_back(index);
    if (Query(mEntries.back()->mType)) mQueries.push_back(index);
    return index;
}

bool AiSkirmishConditions::Status(unsigned index,Unit* unit) {
    if (index>=mEntries.size()) {
        gpg::LOG_Printf("Requesting Condition status for a non-existing condition through Id");
        return false;
    }
    auto& entry=*mEntries[index];
    if (!entry.mOnDemand) return entry.mResult;
    if (!mBrain) throw std::logic_error("unbound skirmish condition task");
    return entry.Evaluate(*mBrain,unit);
}
} // namespace Moho
