#include "AiSkirmishConditions.h"
#include "AiBrainSkirmishState.h"
#include "AiSkirmishGlobalUtility.h"
#include "CAiBrain.h"
#include "Sim.h"
#include "SimArmy.h"
#include <stdexcept>

namespace Moho {
bool AiSkirmishConditionStatus::OnDemand(ESkirmishConditionType type) {
    // The switch at 0x928310 uses the 68-byte jump table at 0x928334.
    static constexpr unsigned char jump[]{
        0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,
        0,0,0,1,1,0,1,1,0,0,0,0,0,0,0,1,
        1,1,1,1,0,0,0,1,1,1,1,0,0,0,0,0,
        0,1,1,0,1,0,0,1,1,1,1,1,1,1,1,1,
        0,1,0,0
    };
    return unsigned(type)<sizeof(jump) && !jump[unsigned(type)];
}

bool AiSkirmishConditionStatus::Evaluate(CAiBrain& brain,Unit* unit) {
    mResult=false;
    return mResult=mEvaluate ? mEvaluate(brain,unit):EvaluateRule(brain,unit);
}

AiSkirmishConditions::AiSkirmishConditions() : CTask(nullptr) {}

AiSkirmishConditions::AiSkirmishConditions(CAiBrain& brain)
    : CTask(nullptr),mBrain(&brain) {
    auto* stage=brain.mTaskStages[4];
    if (!stage) throw std::logic_error("missing skirmish condition task stage");
    stage->NewThread(this,false);
}

int AiSkirmishConditions::Execute() {
    if (mCached.empty()) return 1;
    if (!mPeriod) throw std::logic_error("zero skirmish condition period");
    // Division is integral before the original x87 rounding call.
    auto budget=mCached.size()/mPeriod+1;
    while (budget--) {
        if (mNextCached>=mCached.size()) {
            mNextCached=0;
            break;
        }
        auto& entry=*mEntries.at(mCached[mNextCached]);
        if (entry.mType!=SKIRMISHCONDITION_EngineerBlueprintPositionQuery &&
            entry.mType!=SKIRMISHCONDITION_EngineerBlueprintDefensiveQuery)
            entry.Evaluate(*mBrain,nullptr);
        ++mNextCached;
    }
    return 1;
}

void AiSkirmishConditions::QueryNext() {
    if (mQueries.empty()) return;
    if (mNextQuery>=mQueries.size()) mNextQuery=0;
    mEntries.at(mQueries[mNextQuery])->Evaluate(*mBrain,nullptr);
    ++mNextQuery;
}

AiSkirmishConditions* CAiBrain::GetSkirmishConditions() const {
    return mSkirmish->mConditions.get();
}
void CAiBrain::StartSkirmishConditions() {
    mSkirmish->mConditions=std::make_unique<AiSkirmishConditions>(*this);
}

void AiSkirmishGlobalUtility::UpdateArmies() {
    if (!mActive) return;
    const auto& armies=mSim->mArmies;
    for (unsigned i=0;i<armies.size();++i) {
        if (mConditionArmy>=armies.size()) mConditionArmy=0;
        auto* army=armies[mConditionArmy];
        auto* brain=army ? army->GetBrain():nullptr;
        if (brain) {
            if (auto* task=brain->GetSkirmishConditions()) {
                task->QueryNext();
                ++mConditionArmy;
                return;
            }
        }
        ++mConditionArmy;
    }
}
} // namespace Moho
