#pragma once
#include "PlatoonTask.h"

namespace Moho {
class Unit;

class PlatoonEngineerAssistTask final : public PlatoonTask {
public:
    PlatoonEngineerAssistTask()=default;
    explicit PlatoonEngineerAssistTask(PlatoonTask&);                         // 0x8cab90
    int Execute() override;                                                   // 0x8caf70
    ScopedWeakPtr<Unit> mBuilder;                                             // +0x40
};

class PlatoonEngineerRepairUnfinishedTask final : public PlatoonTask {
public:
    PlatoonEngineerRepairUnfinishedTask()=default;                             // 0x8d2730
    explicit PlatoonEngineerRepairUnfinishedTask(PlatoonTask&);               // 0x8d2750
    int Execute() override;                                                   // 0x8d2b30
    ScopedWeakPtr<Unit> mBuilder;                                             // +0x40
};
} // namespace Moho
