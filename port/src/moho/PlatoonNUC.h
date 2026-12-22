#pragma once
#include "EntitySet.h"
#include "PlatoonTask.h"

namespace Moho {
class Unit;
class CAiBrain;
class SimArmy;
class PlatoonNUCTask final : public PlatoonTask {
public:
    PlatoonNUCTask()=default;
    explicit PlatoonNUCTask(PlatoonTask& parent);                              // 0x8fc550
    int Execute() override;                                                   // 0x8fc9e0

    float mRange=0.f;                                                         // +0x40
    ScopedWeakPtr<Unit> mCannon;                                               // +0x44
    UnitSet mCargo;                                                            // +0x50
private:
    int Build(Unit&,CAiBrain&);
    int Launch(Unit&,SimArmy&);
    int Dispatch(Unit&,SimArmy&);
};
} // namespace Moho
