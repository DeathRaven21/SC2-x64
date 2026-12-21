#pragma once
#include "CommandDispatch.h"
#include "CommandTask.h"
#include <memory>

namespace Moho {
class CUnitCommandQueue;

// The initial child of a normal dispatcher waits for construction to end
// and, for units with motion, for detachment from the parent entity.
class CUnitGetBuiltTask final : public CCommandTask {
public:
    CUnitGetBuiltTask()=default;
    explicit CUnitGetBuiltTask(CCommandTask& parent) : CCommandTask(parent) {}
    int Execute() override;                                                    // 0x6d5e50
};

std::unique_ptr<IAiCommandDispatch> CreateCommandDispatch(                     // 0x653480
    Unit&,CUnitCommandQueue* queue=nullptr);
std::unique_ptr<IAiCommandILDispatch> CreateCommandILDispatch(Unit&);          // 0x653500
void COMMAND_RegisterBuildTasks();
} // namespace Moho
