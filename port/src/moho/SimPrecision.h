#pragma once

namespace Moho {

// At 0x86be1c the PC simulation worker selects _PC_24 with _MCW_PC.
// Other callers, including the standalone comparison harness, start at
// _PC_53. Changing the x87 control word alone has no effect on x64 SSE
// arithmetic. Round the affected operations explicitly within this scope.
// A local game can dispatch a beat on the same thread that runs its UI.
class SimPrecision {
    inline static thread_local bool active=false;
    bool previous=active;
public:
    SimPrecision() { active=true; }
    ~SimPrecision() { active=previous; }
    SimPrecision(const SimPrecision&)=delete;
    SimPrecision& operator=(const SimPrecision&)=delete;
    static bool Single() { return active; }
};
} // namespace Moho
