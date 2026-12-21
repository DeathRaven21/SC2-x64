#include "PlatoonEngineerExpansion.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishStrategicManager.h"
#include "CAiBrain.h"
#include "Platoon.h"
#include "SimArmy.h"
#include "Unit.h"
#include <stdexcept>

namespace Moho {
int PlatoonEngineerExpansionBaseTask::Execute() {
    if (!mPhase) {
        ++mPhase;
        return 5;
    }
    if (mPhase!=1) return 1;
    // UnitCompleted can form a new platoon and satisfy the receiving
    // base's engineer quota. Take a snapshot, then query for each member.
    auto units=mPlatoon->Units();
    for (auto* entity:units.mMembers) {
        auto& unit=*static_cast<Unit*>(entity);
        auto* brain=mPlatoon->mArmy->GetBrain();
        auto* manager=brain ? brain->GetStrategicManager():nullptr;
        if (!manager) throw std::logic_error("expansion task requires strategic AI");
        auto* target=manager->BaseNeedingEngineer();
        auto* current=unit.mSkirmishBase;
        if (target) {
            if (current) current->UnitDestroyed(unit);
            target->UnitCompleted(unit);
        } else if (current) current->UnitIdle(unit);
    }
    return kTaskDone;
}
} // namespace Moho
