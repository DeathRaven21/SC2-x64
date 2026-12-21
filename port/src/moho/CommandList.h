#pragma once
#include "CUnitCommand.h"

namespace Moho {
// Scoped links detach on destruction and require explicit relinking on copy.
// The archive and reflection system see the original WeakPtr element type.
using CUnitCommandList=std::vector<ScopedWeakPtr<CUnitCommand>>;
// Immediate orders have a separate list and no queue status broadcaster.
class CUnitCommandIL {
public:
    explicit CUnitCommandIL(Unit* unit=nullptr) : mUnit(unit) {}              // 0x794d80
    void Append(CUnitCommand* command) {                                       // 0x7f9f00
        InsertWeak(mCommands,mCommands.size(),1,ScopedWeakPtr<CUnitCommand>(command));
    }
    Unit* mUnit;
    CUnitCommandList mCommands;
};

void ReserveCommands(CUnitCommandList&,unsigned capacity);                     // 0x7f72e0
void COMMAND_RegisterList();
} // namespace Moho
