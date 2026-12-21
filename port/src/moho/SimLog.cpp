#include "SimLog.h"
#include "Sim.h"
#include <cstdarg>
#include <cstdio>

namespace Moho {
void SIM_Log(Sim& sim,const char* format,...) {
    if (!sim.mLogFile) return;
    std::va_list args;
    va_start(args,format);
    std::vfprintf(sim.mLogFile,format,args);
    va_end(args);
}
} // namespace Moho
