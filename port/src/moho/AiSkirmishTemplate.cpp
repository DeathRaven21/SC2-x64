#include "AiSkirmishItem.h"
#include "AiEventVector.h"
#include "AiConditionVector.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishStrategicManager.h"
#include "AiSkirmishConditions.h"
#include "AiSkirmishGlobalUtility.h"
#include "AiConstructionUtility.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SkirmishBlueprint.h"
#include "UnitBlueprint.h"
#include "gpg/Log.h"
#include <cstring>
#include <stdexcept>

namespace Moho {
AiSkirmishItem::AiSkirmishItem(CAiBrain& brain,const char* base,const RAiSkirmishItemBlueprint& bp)
    : mBrain(&brain),mShared(bp.mInstanceCount>0 && *bp.mSharedInstanceCount.c_str()),mBlueprint(&bp),
      mName(bp.mBlueprintId.c_str()),mPriority(bp.mBasePriority),mValid(true),mBaseName(base) {
    auto initialize=[&] {
        for (const auto& rules:bp.mConditions) {
            std::vector<unsigned> ids;
            for (const auto& rule:rules) {
                auto* task=brain.GetSkirmishConditions();
                if (!task || !brain.mSim || !brain.mSim->mConstruction)
                    throw std::logic_error("missing skirmish condition services");
                ids.push_back(task->Register(mBaseName.c_str(),rule,bp,*brain.mSim->mConstruction));
            }
            InsertConditionGroups(mConditions,mConditions.size(),1,ids);
        }
        ConditionsMet(nullptr);
    };
    initialize();
    // 0x9493f0 runs registration a second time for form items. The registry
    // reuses matching IDs, while the item retains a second set of groups.
    if (dynamic_cast<const RAiSkirmishFormBlueprint*>(&bp)) initialize();
}

void AiSkirmishManager::Append(AiSkirmishItem& item) {
    AppendEventLink(mItems,&item);
    if (!mUnknown2e) item.ConditionsMet(nullptr);
    mSort=true;
}

namespace {
template<class T> void AddToManager(AiSkirmishManager* job,AiSkirmishBaseState& state,
                                    RAiSkirmishItemBlueprint& spec) {
    if (!job || !state.mBrain) throw std::logic_error("unbound skirmish base");
    auto item=std::make_unique<T>(*state.mBrain,state.mName.c_str(),spec);
    auto* entry=item.get();
    job->mOwnedItems.push_back(std::move(item));
    job->Append(*entry);
}
} // namespace

void AiSkirmishBase::AddItem(RAiSkirmishItemBlueprint& spec) {
    auto& state=*mState;
    if (spec.AsEngineer()) AddToManager<AiSkirmishEngineerItem>(state.mEngineers.get(),state,spec);
    else if (spec.AsFactory()) AddToManager<AiSkirmishFactoryItem>(state.mFactories.get(),state,spec);
    else if (spec.AsForm()) AddToManager<AiSkirmishFormItem>(state.mFormations.get(),state,spec);
}

void AiSkirmishBase::ApplyTemplate(const char* name,bool startup) {
    auto& state=*mState;
    auto& rules=state.Rules();
    auto& brain=*state.mBrain;
    auto* manager=brain.GetStrategicManager();
    if (!manager) throw std::logic_error("missing skirmish strategic manager");
    auto* spec=state.mBlueprint=name ? rules.FindSkirmishBase(RResId(name)):nullptr;
    if (!spec) return;
    if (spec->mMaxEngineers>=0) state.mEngineerLimit=spec->mMaxEngineers;
    state.mMassTarget=spec->mMinMassPercentFull;
    int difficulty=manager->mDifficulty;
    auto eligible=[&](const RAiSkirmishItemBlueprint& item) {
        if (item.mMinDifficultyLevel>difficulty) return false;
        for (const auto& group:spec->mBaseItemGroups)
            for (const auto& key:item.mItemGroups)
                if (!std::strcmp(group.c_str(),key.c_str())) return true;
        return false;
    };

    int starts=0;
    if (auto* catalog=rules.SkirmishEngineers()) {
        auto engineers=*catalog;
        for (auto& [key,item]:engineers) {
            if (!item || !eligible(*item)) continue;
            if (item->mUnitToBuild=="ResearchStation") {
                if (!brain.mSim->mSkirmish) throw std::logic_error("missing skirmish global utility");
                if (!brain.mSim->mSkirmish->mResearchRequired) continue;
            }
            if (!brain.mSim->mConstruction) throw std::logic_error("missing skirmish construction utility");
            if (auto* bp=brain.mSim->mConstruction->FindTemplate(item->mUnitToBuild)) {
                if (!brain.mArmy || !brain.mArmy->mVariable.mCategories[0].mSet.Contains(bp->mBlueprintOrdinal))
                    continue;
            }
            if (item->mStartupItem && !startup) continue;
            if (spec->mListItems) gpg::LOG_Printf("AI Adding Engineer Item: %s",key.c_str());
            AddItem(*item);
            if (item->mStartupItem) ++starts;
        }
    }
    // The whole engineer pass sees the previous target. New startup items
    // affect subsequent condition checks after that pass finishes.
    if (starts) manager->mStartupTarget+=starts;
    auto append=[&](const auto* catalog,const char* format) {
        if (!catalog) return;
        auto items=*catalog;
        for (auto& [key,item]:items) {
            if (!item || !eligible(*item)) continue;
            if (spec->mListItems) gpg::LOG_Printf(format,key.c_str());
            AddItem(*item);
        }
    };
    append(rules.SkirmishFactories(),"AI Adding Factory Item: %s");
    append(rules.SkirmishForms(),"AI Adding Form Item: %s");
}
} // namespace Moho
