#pragma once
#include "ClientManager.h"
#include <functional>
#include <memory>
#include <string>

namespace Moho {
class CNetTCPConnection;

// One local player and one peer confined to IPv4 loopback. Each instance
// owns a single session. Poll from the same thread as the client manager.
class LocalPeer {
public:
    enum class Status { Idle, Listening, Connecting, Waiting, Ready, Closing,
                        Closed, Cancelled, TimedOut, Dropped, Failed };
    explicit LocalPeer(unsigned timeoutMs=60000);
    ~LocalPeer();
    LocalPeer(const LocalPeer&)=delete;
    LocalPeer& operator=(const LocalPeer&)=delete;

    bool Listen();
    bool Join(unsigned port);
    unsigned Port() const;
    unsigned TimeoutMs() const;
    unsigned Seat() const;
    Status State() const;
    bool Ready() const;
    bool Disconnected() const;
    const std::string& LastError() const;
    void SetCancellation(std::function<bool()>);

    // False means terminal. PollBeat returns true only when the specified
    // beat is fully acknowledged. A pending beat has its own time limit.
    bool Poll();
    bool PollBeat(unsigned beat);
    bool WaitReady();
    std::unique_ptr<IClientManager> TakeClients();
    void Close();
    void Cancel();

    // The existing client payload message (0x37) carries setup information
    // and receipts independently of orders. The callback runs within Poll.
    using Payload=std::function<void(const gpg::MemBuffer<const char>&)>;
    void SetPayloadHandler(Payload);
    bool SendPayload(const void*,unsigned size);

private:
    struct Impl;
    std::shared_ptr<Impl> mImpl;
    std::unique_ptr<IClientManager> mClients;
    void Attach(CNetTCPConnection&);
};
} // namespace Moho
