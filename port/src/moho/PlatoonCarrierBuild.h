#pragma once
#include "EntitySet.h"
#include "PlatoonTask.h"

namespace Moho {
class Unit;
void StartPlatoonCarriers(PlatoonTask&,Sim&);

class PlatoonCarrierBuildTask final : public PlatoonTask {
public:
    PlatoonCarrierBuildTask()=default;
    PlatoonCarrierBuildTask(PlatoonTask& parent,Unit* carrier);              // 0x8c6750
    int Execute() override;                                                   // 0x8c6a70

    ScopedWeakPtr<Unit> mCarrier;                                             // +0x40
    UnitSet mCargo;                                                           // +0x48
};
} // namespace Moho
