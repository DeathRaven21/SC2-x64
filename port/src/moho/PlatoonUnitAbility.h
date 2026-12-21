#pragma once
#include "EntityCategory.h"
#include "PlatoonTask.h"

namespace Moho {
class Unit;

// The neural plans can schedule more than one use on the same thread.
// The newest use runs first, then its siblings resume in stack order.
class PlatoonUseAbilityTask final : public PlatoonTask {
public:
    PlatoonUseAbilityTask()=default;
    PlatoonUseAbilityTask(PlatoonTask&,Unit&,const char*,int,unsigned,bool,
                          const EntityCategory&);                            // 0x909420
    int Execute() override;                                                  // 0x909820

    ScopedWeakPtr<Unit> mUnit;                                               // +0x40
    std::string mAbility;                                                    // +0x48
    EntityCategory mTargets;                                                 // +0x68
    int mRadius=0;                                                           // +0x90
    unsigned mThreshold=0;                                                   // +0x94
    int mComparison=0;                                                       // +0x98
};

void StartPlatoonAbilities(PlatoonTask&,Unit&);                               // 0x909c40
} // namespace Moho
