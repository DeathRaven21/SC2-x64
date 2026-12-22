#pragma once
#include "LogConsole.h"

namespace Moho {
void SIM_RegisterDebugCommands();
void SIM_SetDiagnosticHandler(LogCommands::Handler);
} // namespace Moho
