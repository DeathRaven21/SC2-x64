#include "AiSkirmishBase.h"
#include "AiEventVector.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishItem.h"
#include "AiSkirmishStrategicManager.h"
#include "AiBrainSkirmishState.h"
#include "CAiBrain.h"
#include "RefDigest.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SkirmishBlueprint.h"
#include "Unit.h"
#include "gpg/Log.h"

namespace Moho {
namespace {
int SharedCount(const ICommandSpending& manager,const std::string& name) {
    auto it=manager.mSharedInstances.find(name);
    return it==manager.mSharedInstances.end() ? 0:it->second;
}

AiSkirmishStrategicManager& Strategy(CAiBrain& brain) {
    if (auto* manager=brain.GetStrategicManager()) return *manager;
    throw std::logic_error("missing skirmish strategic manager");
}
} // namespace

std::string AiSkirmishConditionStatus::Name() const {
    auto value=mType;
    return REF_GetLexical({&value,gpg::RTYPE_Of<ESkirmishConditionType>()});
}

bool AiSkirmishItem::ConditionsMet(Unit* unit) {
    auto* bp=mBlueprint;
    if (!bp || !mBrain || !mBrain->mSim) throw std::logic_error("missing skirmish item context");
    auto fail=[&](const char* reason) {
        if (bp->mAnnounceFail && mBrain->mArmy)
            gpg::LOG_Printf("*AI LOG: Brain %i: Skirmish Item Failed due to %s - %s",
                            int(mBrain->mArmy->mConstant.mIndex),reason,mName.c_str());
        return mValid=false;
    };
    if (auto* engineer=dynamic_cast<const RAiSkirmishEngineerBlueprint*>(bp)) {
        if (unsigned(mBrain->mSim->mTick)<=1800 && !engineer->mStartupItem) {
            auto& manager=Strategy(*mBrain);
            if (manager.mStartupCount<manager.mStartupTarget) return mValid=false;
        }
    }
    if (bp->mInstanceCount>0) {
        if (mShared) {
            if (!mBrain->mCommandSpending) throw std::logic_error("unbound shared instance count");
            if (SharedCount(*mBrain->mCommandSpending,bp->mSharedInstanceCount)>=bp->mInstanceCount)
                return fail("shared instance count");
        } else if (mCount>=bp->mInstanceCount) return fail("instance count");
    }
    if (bp->mMaxInstanceCount>0 && mStarts>=bp->mMaxInstanceCount)
        return fail("maximum instance count having been reached before");
    if (mConditions.empty()) return mValid=true;
    auto* task=mBrain->GetSkirmishConditions();
    if (!task) throw std::logic_error("missing skirmish conditions task");
    auto& entries=task->mEntries;
    for (const auto& group:mConditions) {
        bool valid=true;
        for (auto index:group) {
            std::string name;
            if (task->Status(index,unit)) continue;
            if (bp->mAnnounceFail && index<entries.size()) name=entries[index]->Name();
            if (bp->mAnnounceFail && mBrain->mArmy)
                gpg::LOG_Printf("*AI LOG: Brain %i: Skirmish Item Failed due to status - ItemName = %s, ConditionName = %s",
                                int(mBrain->mArmy->mConstant.mIndex),mName.c_str(),name.c_str());
            valid=false;
            break;
        }
        if (valid) return mValid=true;
    }
    return mValid=false;
}

namespace {
AiSkirmishItem* Choose(const AiSkirmishManager& manager,Unit* unit) {
    int priority=-1;
    std::vector<AiSkirmishItem*> choices;
    for (auto* item:manager.mItems) {
        if (priority>=0 && item->mPriority<priority) break;
        if (unit && !item->CanApply(*unit)) continue;
        if (item->ConditionsMet(unit)) {
            AppendEventLink(choices,item);
            priority=item->mPriority;
        }
    }
    if (choices.empty()) return nullptr;
    if (!manager.mBrain || !manager.mBrain->mSim || !manager.mBrain->mSim->mRandom)
        throw std::logic_error("missing skirmish random stream");
    auto& rng=manager.mBrain->mSim->mRandom->mTwister;
    return choices[rng.Integer(0,unsigned(choices.size()))];
}
} // namespace

AiSkirmishItem* AiSkirmishManager::Pick(Unit& unit) const { return Choose(*this,&unit); }
AiSkirmishItem* AiSkirmishManager::Pick() const { return Choose(*this,nullptr); }

void AiSkirmishBase::UndoItemStart(Unit& unit) {
    auto* item=unit.mSkirmishItem;
    if (!item) return;
    --item->mStarts;
    auto* bp=dynamic_cast<const RAiSkirmishEngineerBlueprint*>(item->mBlueprint);
    if (bp && bp->mStartupItem) {
        if (!mState->mBrain) throw std::logic_error("unbound skirmish base");
        --Strategy(*mState->mBrain).mStartupCount;
    }
}
} // namespace Moho
