#pragma once
#include "PlatoonTask.h"

namespace Moho {
class PlatoonEngineerExpansionBaseTask final : public PlatoonTask {
public:
    PlatoonEngineerExpansionBaseTask()=default;
    explicit PlatoonEngineerExpansionBaseTask(PlatoonTask& parent) : PlatoonTask(&parent) {} // 0x8ceed0
    int Execute() override;                                                   // 0x8ceda0
};
} // namespace Moho
