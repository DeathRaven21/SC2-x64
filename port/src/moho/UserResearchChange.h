#pragma once
#include "Broadcaster.h"

namespace Moho {
class UserArmy;
// The focus army is alive for the duration of its synchronous ApplyResearch.
// UI owners subscribe on that same thread and keep no pointer to a retired army.
struct UserResearchChange {
    const UserArmy& army;
    unsigned id;
    static Broadcaster<UserResearchChange>& Updates() {
        static thread_local Broadcaster<UserResearchChange> events;
        return events;
    }
};
} // namespace Moho
