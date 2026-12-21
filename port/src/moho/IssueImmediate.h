#pragma once

namespace Moho {
class Sim;
class CUnitCommand;
struct SUnitCommand;
struct CommandUnits;

// Shared by all participants. A command may be created even if none of the
// participants have sufficient resources to perform it.
CUnitCommand* UNIT_IssueImmediateCommand(Sim&,const SUnitCommand&,const CommandUnits&); // 0x7f9fc0
} // namespace Moho
