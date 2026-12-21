#pragma once
#include "NetUDP.h"
#include <functional>

namespace Moho {

// The host schedules the closure on a worker and releases its copy after
// completion. It must not run the closure inline during Launch.
struct NetUDPWorkerHost : NetUDPHost {
    using Work=std::function<void()>;
    virtual int64_t FileTime() = 0;                                          // 100 ns ticks
    virtual void Launch(Work) = 0;
    virtual void SetupWorker(const char* name,int priority) = 0;
    virtual void Wait(void* socketEvent,unsigned milliseconds,bool alertable) = 0;
    virtual bool PacketLogEnabled() const { return true; }
};

} // namespace Moho
