#pragma once
#include "NetConnector.h"
#include "NetTCP.h"
#include "gpg/PipeStream.h"

namespace Moho {

struct WeakLink;
class CNetTCPConnector;

// The host fills both result flags for the zero-time write/exception poll.
// A connect in progress can report either or both, independently of the count.
struct NetTCPConnectorHost : NetTCPHost {
    virtual int SelectConnect(NetSocket,bool& writable,bool& except)=0;
};

class CNetTCPConnection final : public INetConnection, private gpg::DListNode {
public:
    enum class State { Pending, Connecting, Waiting, Connected, ReadClosed, Failed };
    uint32_t Address() const override { return mAddress; }                     // 0x4b1100
    uint16_t Port() const override { return mPort; }                          // 0x4b1110
    float Latency() const override { return 100.f; }                          // 0x4b1120
    float LastReceiveAge() const override;                                    // 0x4b20b0
    void Send(const CMessage&) override;                                      // 0x4b20c0
    void CloseSend() override;                                                // 0x4b2110
    std::string AddressString() const override;                                // 0x4b2130
    void Disconnect() override { mDisconnect=true; }                          // 0x4b1130
    uint64_t SteamId() const override { return 0; }                           // 0x4b1140

    NetSocket Socket() const { return mSocket; }                              // 0x4b10d0
    State GetState() const { return mState; }                                 // 0x4b10e0
private:
    friend class CNetTCPConnector;
    CNetTCPConnection(CNetTCPConnector&,NetSocket,uint32_t,uint16_t,State);     // 0x4b1240
    ~CNetTCPConnection();                                                      // 0x4b1390
    void Push();                                                               // 0x4b1450
    void Pull();                                                               // 0x4b1600

    CNetTCPConnector& mOwner;
    NetSocket mSocket;
    uint32_t mAddress;
    uint16_t mPort;
    State mState;
    int64_t mLastReceive;
    gpg::PipeStream mInput,mOutput;
    std::array<char,2048> mBuffer;
    unsigned mUnsent=0;
    bool mSendClosed=false;
    CMessageReader mReader;
    bool mSendError=false,mReadClosed=false,mDisconnect=false;
};

// Connections are owned by the connector. A Disconnect marks the connection
// for removal by Poll or Dispatch, including from inside a receiver callback.
class CNetTCPConnector final : public INetConnector {
public:
    CNetTCPConnector(NetTCPConnectorHost&,NetSocket,void* wakeEvent=nullptr);   // 0x4b25e0
    ~CNetTCPConnector() override;                                             // 0x4b2610, 0x4b2670
    CNetTCPConnector(const CNetTCPConnector&)=delete;
    CNetTCPConnector& operator=(const CNetTCPConnector&)=delete;
    void Release() override { delete this; }                                  // 0x4b1170
    ENetProtocol Protocol() const override { return NETPROTO_TCP; }          // 0x4b1180
    uint16_t LocalPort() const override;                                      // 0x4b2770
    INetConnection* Connect(uint64_t) override { return nullptr; }            // 0x4b1190
    CNetTCPConnection* Connect(uint32_t address,uint16_t port) override;      // 0x4b27a0
    bool Pending(uint64_t&) override { return false; }                        // 0x4b11a0
    bool Pending(uint32_t& address,uint16_t& port) override;                 // 0x4b2a10
    INetConnection* Accept(uint64_t) override { return nullptr; }             // 0x4b11b0
    CNetTCPConnection* Accept(uint32_t address,uint16_t port) override;       // 0x4b2a70
    void Reject(uint64_t) override {}                                         // 0x4b11c0
    void Reject(uint32_t address,uint16_t port) override;                     // 0x4b2bc0
    void Send(const CMessage&,INetConnection*) override {}                    // 0x4b11d0
    void Poll() override;                                                      // 0x4b2cd0
    // Opt-in publication for a synchronous local connection. The original
    // Poll and Dispatch leave small inline pipe writes private.
    void FlushPending();
    void Dispatch() override;                                                  // 0x4b3150
    void SetEvent(void*) override;                                             // 0x4b3180
    NetStats GetStats(int) override { return {}; }                            // 0x4b11e0
    std::weak_ptr<INetConnector> Self() const override { return mSelf; }       // 0x4b1210
private:
    friend class CNetTCPConnection;
    struct SPartialConnection;
    using State=CNetTCPConnection::State;
    CNetTCPConnection* Find(uint32_t address,uint16_t port,State);
    void Promote(SPartialConnection&,uint16_t);                               // 0x4b2f10

    NetTCPConnectorHost& mHost;
    WeakLink* mWeakHead=nullptr;
    NetSocket mListener;
    gpg::DListNode mConnections,mPartial;
    void* mWakeEvent;
    std::weak_ptr<INetConnector> mSelf;
};

std::unique_ptr<CNetTCPConnector> NET_MakeTCPConnector(NetTCPConnectorHost&,
                                                        uint16_t port);        // 0x4b24d0

} // namespace Moho
