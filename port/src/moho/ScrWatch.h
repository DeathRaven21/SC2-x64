#pragma once
#include "LuaObject.h"
#include "ScrBreakpoint.h"
#include <vector>

namespace Moho {
struct CVirtualFileSystem;
class ScrPauseQueue;

struct ScrWatch {
    ScrWatch(const std::string& name,const LuaObject& value)
        : mName(name),mValue(value) {}                                           // 0x50e5a0
    virtual ~ScrWatch()=default;                                                 // 0x50e610
    std::string mName;
    LuaObject mValue;
};

// Fetch the latest paused thread under the pause lock. Watch values are
// owning VM references. Clear the vectors before destroying the Lua state.
void SCR_CallStack(const ScrPauseQueue&,std::vector<ScrActivation>&,
                   CVirtualFileSystem* fileSystem=nullptr);                      // 0x4e91e0
void SCR_Locals(const ScrPauseQueue&,int level,std::vector<ScrWatch>&);          // 0x4e95d0
void SCR_Globals(const ScrPauseQueue&,std::vector<ScrWatch>&);                   // 0x4e9a10

} // namespace Moho
