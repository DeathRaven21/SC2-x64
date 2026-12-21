#pragma once
#include "NetSteam.h"
#include <functional>

namespace Moho {

// Callback payloads are packed on the Steam side. The session request is
// one 64-bit ID. The failure record appends a single byte after the ID.
class SteamSessionCallback {
public:
    enum Event : unsigned { Request=1202,Failure=1203 };
    SteamSessionCallback(CNetSteamConnector& owner,Event type) : mOwner(owner),mType(type) {}
    unsigned Id() const { return mType; }
    unsigned Size() const { return mType==Request ? 8 : 9; }                   // 0x4aee60, 0x4aef10
    void Run(const void* payload);                                            // 0x4aee30, 0x4aeee0
    void Run(const void* payload,bool,uint64_t) { Run(payload); }              // 0x4aee40, 0x4aeef0
private:
    friend class CNetSteamConnector;
    CNetSteamConnector& mOwner;
    Event mType;
    bool mRegistered=false;
};

// One host per connector. The platform supplies a wake signal shared by
// Wake/Wait/Reset and queues failures for the application thread. It must
// stop delivering a callback when Unregister returns.
struct SteamWorkerHost : SteamPeerHost {
    using Work=std::function<void()>;
    virtual void Register(SteamSessionCallback&)=0;
    virtual void Unregister(SteamSessionCallback&) noexcept=0;
    virtual void CreateSignal()=0;
    virtual int64_t FileTime()=0;                                             // 100 ns ticks
    virtual void Launch(Work);
    virtual void SetupWorker(const char* name,int priority)=0;
    virtual void RunCallbacks()=0;
    virtual void Wait(unsigned milliseconds)=0;
    virtual void Reset()=0;
    virtual void AcceptSession(uint64_t id)=0;
    virtual void Post(Work)=0;
    virtual bool PacketLogEnabled() const { return true; }
};

} // namespace Moho
