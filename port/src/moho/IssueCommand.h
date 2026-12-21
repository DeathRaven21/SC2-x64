#pragma once
#include "CommandUnits.h"
#include "UnitCommand.h"

namespace Moho {
class Sim;

// The callee at 0x7fd000 gets a separate copy of the filtered selection for
// each prospective participant. The source selection belongs to the caller.
using CommandAdmission=bool (*)(const SUnitCommand&,Unit&,bool clear,CommandUnits);
bool CheckCanTakeDamage(Unit&);                                                // 0x6abd50
bool CheckCanBeKilled(Unit&);                                                  // 0x6abd50
bool UNIT_CanIssueCommand(const SUnitCommand&,Unit&,bool clear,CommandUnits); // 0x7fd000
void FilterCommandUnits(Sim&,const SUnitCommand&,CommandUnits&);               // 0x7fcae0
CUnitCommand* UNIT_IssueCommand(Sim&,const SUnitCommand&,const CommandUnits&,
                                bool clear,CommandAdmission);                 // 0x7ff010
CUnitCommand* UNIT_IssueAlternateCommand(Sim&,const SUnitCommand&,const CommandUnits&,
                                         bool clear,CommandAdmission);        // 0x7ff210
CUnitCommand* UNIT_IssueRallyCommand(Sim&,const SUnitCommand&,const CommandUnits&,bool clear); // 0x7ff410
} // namespace Moho
