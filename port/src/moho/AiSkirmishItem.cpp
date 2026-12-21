#include "AiSkirmishItem.h"
#include "CAiBrain.h"
#include "CommandCosts.h"
#include "SkirmishBlueprint.h"
#include <stdexcept>

namespace Moho {
void ICommandSpending::AddInstance(const std::string& key) {
    auto [at,inserted]=mSharedInstances.emplace(key,1);
    if (!inserted) ++at->second;
}
void ICommandSpending::RemoveInstance(const std::string& key) {
    // 0x961b50 creates a missing entry with zero, but decrements an
    // existing zero. Negative counts therefore remain observable.
    auto [at,inserted]=mSharedInstances.emplace(key,0);
    if (!inserted) --at->second;
}

void AiSkirmishItem::AddInstance() {
    if (!mShared) { ++mCount; return; }
    if (!mBrain || !mBrain->mCommandSpending || !mBlueprint)
        throw std::logic_error("shared skirmish item has no manager or blueprint");
    mBrain->mCommandSpending->AddInstance(mBlueprint->mSharedInstanceCount);
}
void AiSkirmishItem::RemoveInstance() {
    if (!mShared) { --mCount; return; }
    if (!mBrain || !mBrain->mCommandSpending || !mBlueprint)
        throw std::logic_error("shared skirmish item has no manager or blueprint");
    mBrain->mCommandSpending->RemoveInstance(mBlueprint->mSharedInstanceCount);
}
} // namespace Moho
