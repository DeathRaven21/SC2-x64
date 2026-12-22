#include "AiSkirmishEvent.h"
#include "AiEventVector.h"
#include "AiSkirmishStrategicManager.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "InfluenceMap.h"
#include "LuaDiagnostic.h"
#include "ReconBlip.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SkirmishBlueprint.h"
#include "UnitBlueprint.h"
#include <algorithm>
#include <climits>
#include <stdexcept>

namespace Moho {
AiSkirmishEvent::AiSkirmishEvent(const RAiSkirmishEventBlueprint& spec) : mSpec(spec) {}

void AiSkirmishEvent::Test(CAiBrain& brain) {
    switch (mSpec.mEventType) {
    case ESKIRMISHEVENT_EconomyStorageGreaterThan: {
        auto* manager=brain.GetStrategicManager();
        if (!manager) return;
        EEconResource resource=ECON_ENERGY;
        ECON_RegisterReflection();
        LuaSetEnum(brain.mSim->mLua,gpg::REF_MakeDynamic(&resource),mSpec.mResType.c_str());
        auto stored=manager->mResources->Available(ESKIRMISHRES_All,resource);
        int amount=stored>=-0x1p31f && stored<0x1p31f ? int(stored):INT_MIN;
        if (amount<=mSpec.mMinimum) return;
        break;
    }
    case ESKIRMISHEVENT_StrategicThreatGreaterThan:
    case ESKIRMISHEVENT_StrategicThreatLessThan: {
        auto& army=*brain.mArmy;
        auto start=army.GetStartPosition();
        auto* map=army.GetInfluenceMap();
        if (!map) throw std::logic_error("missing event influence map");
        const auto value=map->ThreatAt({start.x,0,start.y},mSpec.mNumRings,false,
                                       mSpec.mThreatType,mSpec.mAlliance);
        if (mSpec.mEventType==ESKIRMISHEVENT_StrategicThreatGreaterThan ?
                value<=mSpec.mThreatValue:value>=mSpec.mThreatValue) return;
        break;
    }
    default: return;
    }
    mTriggered=true;
    Notify();
}

AiSkirmishEventManager::AiSkirmishEventManager() : CTask(nullptr) {}

AiSkirmishEventManager::AiSkirmishEventManager(CAiBrain& brain) : CTask(nullptr) {
    Start(brain);
}

void AiSkirmishEventManager::Start(CAiBrain& brain) {
    auto* stage=brain.mTaskStages[4];
    if (!stage || mThread) throw std::logic_error("invalid skirmish event task stage");
    mBrain=&brain;
    mNextEvent=mElapsed=0;
    mPeriod=50;
    stage->NewThread(this,false);
    for (int i=0;i<11;++i) mEvents.try_emplace(ESkirmishEventType(i));
}

void AiSkirmishEventManager::Add(const RAiSkirmishResponseBlueprint& spec) {
    auto response=std::make_unique<AiSkirmishResponse>();
    response->mBrain=mBrain;
    response->mBlueprint=&spec;
    std::vector<std::unique_ptr<AiSkirmishEvent>> pending;
    for (const auto& definition:spec.mEvents) {
        auto event=std::make_unique<AiSkirmishEvent>(definition);
        if (!definition.mCategoryString.empty()) {
            if (!mBrain || !mBrain->mSim || !mBrain->mSim->mRules)
                throw std::logic_error("missing skirmish event rules");
            event->mCategory=mBrain->mSim->mRules->ParseCategory(definition.mCategoryString.c_str());
        }
        AppendEventLink(event->mResponses,response.get());
        AppendEventLink(response->mEvents,event.get());
        pending.push_back(std::move(event));
    }
    // Only publish event pointers after the complete set has been parsed.
    auto& events=response->mEvents;
    mOwnedEvents.reserve(mOwnedEvents.size()+pending.size());
    mResponses.push_back(std::move(response));
    for (auto& event:pending) mOwnedEvents.push_back(std::move(event));
    for (auto* event:events) {
        AppendEventLink(mEvents[event->mSpec.mEventType],event);
        auto mode=event->mSpec.mRepeatType;
        if (mode==ESKIRMISHEVENTREPEAT_RepeatTest || mode==ESKIRMISHEVENTREPEAT_TrueOnceRepeatTest)
            AppendEventLink(mRepeat,event);
    }
}

int AiSkirmishEventManager::Execute() {
    if (mRepeat.empty()) {
        mElapsed=0;
        return int(mPeriod);
    }
    if (!mPeriod) throw std::logic_error("zero skirmish event period");
    // The original divides before it converts the batch count to floating point.
    auto count=std::max<std::size_t>(1,mRepeat.size()/mPeriod);
    ++mElapsed;
    while (count--) {
        if (mNextEvent>=mRepeat.size()) {
            Prune();
            auto delay=mPeriod-mElapsed;
            mElapsed=mNextEvent=0;
            return int(delay);
        }
        mRepeat[mNextEvent++]->Test(*mBrain);
    }
    return 1;
}

void AiSkirmishEventManager::Prune() {
    for (std::size_t i=0;i<mRepeat.size();++i) {
        auto* event=mRepeat[i];
        if (event->mSpec.mRepeatType==ESKIRMISHEVENTREPEAT_TrueOnceRepeatTest && event->mTriggered) {
            mRepeat.erase(mRepeat.begin()+i);
            // 0x9359d9 reloads begin before the loop increment. The new first
            // entry is next considered on the following sweep.
            i=0;
        }
    }
}

void AiSkirmishEventManager::EnemyUnitSighting(const ReconBlip& blip) {
    auto& owner=*mBrain->mArmy;
    if (!blip.Flag4(owner.mConstant.mIndex)) return;
    auto* unit=blip.mSource.Get();
    if (!unit || owner.IsAlly(unit->mArmy ? unit->mArmy->mConstant.mIndex:~0u)) return;
    auto* bp=unit->GetUnitBlueprint();
    if (!bp) return;
    for (auto* event:mEvents[ESKIRMISHEVENT_EnemyUnitSighting]) {
        if (!event->mCategory.mSet.Contains(bp->mBlueprintOrdinal)) continue;
        event->mCount=int(unsigned(event->mCount)+1);
        if (event->mCount>=event->mSpec.mMinimum) {
            event->mTriggered=true;
            event->Notify();
        }
    }
}

void AiSkirmishEventManager::Signal(ESkirmishEventType type) {
    for (auto* event:mEvents[type]) {
        event->mTriggered=true;
        event->Notify();
    }
}
} // namespace Moho
