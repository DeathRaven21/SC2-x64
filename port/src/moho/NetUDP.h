#pragma once
#include "NetConnector.h"
#include "NetDatagram.h"
#include "NetNAT.h"
#include "NetPacket.h"
#include "NetPacketLog.h"
#include "gpg/MD5.h"
#include "gpg/PipeStream.h"
#include "gpg/ZLibOutputFilterStream.h"
#include <deque>
#include <list>
#include <mutex>

namespace Moho {

struct NetUDPHost : NetDatagramHost {
    virtual int SocketName(NetSocket,uint32_t& address,uint16_t& port) = 0;
    virtual bool SignalSocketEvent(void*) = 0;
    virtual bool Notify(void*) = 0;
    virtual int64_t Ticks() const;
};

struct UDPSettings {
    int ackDelay=25,sendDelay=25;                                             // 0x1527780, 0x1527784
    int minRetry=100,maxRetry=1000;
    int maxSendRate=2048,maxBacklog=2048;
    int compression=1;
    float retryScale=1.0f;
    int retryExtra=25;
    int debug=0;
    NetPacketLogHost* packetLog=nullptr;
};

struct NetUDPWorkerHost;
class CNetUDPConnector;
class CNetUDPConnection final : public INetConnection {
public:
    CNetUDPConnection(CNetUDPConnector&,unsigned state,uint32_t address,uint16_t port); // 0x4b3780
    ~CNetUDPConnection();                                                     // 0x4b3bf0
    uint32_t Address() const override { return mAddress; }                     // 0x4b3600
    uint16_t Port() const override { return mPort; }                           // 0x4b3610
    float Latency() const override;                                           // 0x4b6ba0
    float LastReceiveAge() const override;                                    // 0x4b6bf0
    void Send(const CMessage&) override;                                      // 0x4b68d0
    void CloseSend() override;                                                // 0x4b6a40
    std::string AddressString() const override;                               // 0x4b6b10
    void Disconnect() override;                                              // 0x4b6cd0
    uint64_t SteamId() const override { return 0; }                           // 0x4b3620
private:
    friend class CNetUDPConnector;
    friend struct UDPTrace;
    void Debug(const char* format,...) const;
    void RemoteHeader(const UDPPacket&);
    bool ProcessConnect(const UDPPacket&);                                    // 0x4b3e20
    void ProcessAnswer(const UDPPacket&);                                     // 0x4b4040
    void Establish();                                                        // 0x4b4370
    bool ProcessHeader(const UDPPacket&);                                     // 0x4b4540
    void ProcessData(UDPPacket::Ptr&);                                        // 0x4b47e0
    void DrainEarly();                                                       // 0x4b49a0
    void CloseInput();
    void ProcessControl(const UDPPacket&);                                    // 0x4b4db0..0x4b4f5f
    void MeasureLatency(const UDPPacket&);                                    // 0x4b4f60
    void DecoderError(const char* reason);                                    // 0x4b5098
    void FlushInput();                                                        // 0x4b5030
    void DispatchInput();                                                     // 0x4b5140
    int64_t RetryDelay(int tries) const;                                      // 0x4b5a70
    int WaitFor(int64_t deadline) const;                                      // 0x4b5af0
    void Acknowledge(uint16_t sequence,int64_t time);                          // 0x4b5b20
    int Backlog(int64_t now);                                                 // 0x4b5b60

    void Dump();                                                             // 0x4b5470
    int SendData();                                                          // 0x4b5c00
    bool Ready(int64_t now);                                                 // 0x4b6060
    UDPPacket::Ptr Handshake(bool answer);                                   // 0x4b6160, 0x4b6220
    UDPPacket::Ptr DataPacket();                                             // 0x4b62f0
    UDPPacket::Ptr Packet(uint8_t type,unsigned size,bool window);            // 0x4b64a0
    void Transmit(UDPPacket::Ptr);                                           // 0x4b6540

    CNetUDPConnector& mOwner;                                                 // +418
    uint32_t mAddress;
    uint16_t mPort;
    int mSendCompression=0,mReceiveCompression=0;
    unsigned mState;
    int64_t mLastSend=0;
    int mBacklog=0;
    int64_t mLastReceive=0,mLastActivity=0;
    int mPingInterval=2000000;
    std::array<char,32> mNonce{},mPeerNonce{};                                // +454, +474
    int64_t mHandshakeTime=0;
    uint16_t mNextSequence=1,mAckSequence=0;
    int64_t mDeadline=0;
    uint16_t mDataSequence=0,mRemoteExpected=0,mExpected=0;
    gpg::PipeStream mOutput;                                                  // +4b8
    std::unique_ptr<gpg::ZLibOutputFilterStream> mEncoder;
    bool mDirty=false;
    unsigned mBuffered=0;
    bool mClosed=false,mSentEnd=false;
    std::list<UDPPacket::Ptr> mUnacked;
    struct Sample { uint16_t sequence; int64_t time; };
    std::array<Sample,128> mSent{};                                           // +528
    NetLatencyWindow mLatencies;                                             // +d28
    float mLatency=0;
    std::list<UDPPacket::Ptr> mEarly;
    uint32_t mReceiveMask=0;
    gpg::PipeStream mInput;                                                   // +da8
    std::unique_ptr<gpg::ZLibOutputFilterStream> mDecoder;
    bool mInputClosed=false,mEnd=false;
    CMessageReader mReader;
    bool mDisconnected=false,mRemove=false;
    uint64_t mWritten=0,mSentBytes=0,mReceivedBytes=0,mRead=0;
    gpg::MD5Context mWriteDigest{},mSendDigest{},mReceiveDigest{},mReadDigest{};
};

class CNetUDPConnector : public INetConnector, public INetNATTraversalHandler {
public:
    // The worker owns the connector until Release drains all connections.
    static CNetUDPConnector* Create(std::shared_ptr<NetUDPWorkerHost>,uint16_t port,
        const std::weak_ptr<INetNATTraversalProvider>& provider={},
        const UDPSettings& settings={});                                     // 0x4b92e0, 0x4b6d60
    ~CNetUDPConnector() override;                                             // 0x4b7290
    void Release() override;                                                 // 0x4b73f0
    ENetProtocol Protocol() const override { return mProtocol; }              // 0x4b36e0
    uint16_t LocalPort() const override;                                      // 0x4b8730
    INetConnection* Connect(uint64_t) override { return nullptr; }            // 0x4b3720
    CNetUDPConnection* Connect(uint32_t,uint16_t) override;                    // 0x4b87a0
    bool Pending(uint64_t&) override { return false; }                         // 0x4b3730
    bool Pending(uint32_t&,uint16_t&) override;                               // 0x4b8910
    INetConnection* Accept(uint64_t) override { return nullptr; }             // 0x4b3740
    CNetUDPConnection* Accept(uint32_t address,uint16_t port) override {
        return Connect(address,port);                                         // 0x4b8a40
    }
    void Reject(uint64_t) override {}                                         // 0x4b3750
    void Reject(uint32_t,uint16_t) override;                                  // 0x4b8a50
    void Send(const CMessage&,INetConnection*) override {}                     // 0x4b3760
    void Poll() override;                                                     // 0x4b8b50
    void Dispatch() override;                                                 // 0x4b8e40
    void Dump() override;                                                    // 0x4b8f70
    void SetEvent(void* event) override;                                      // 0x4b9070
    NetStats GetStats(int milliseconds) override;                             // 0x4b90c0
    std::weak_ptr<INetConnector> Self() const override { return mSelf; }       // 0x4b36f0

    void Prepare(gpg::fastvector<char>&) override;                            // 0x4b9170
    void Queue(uint32_t,uint16_t,const char*,unsigned) override;              // 0x4b91d0

protected:
    friend class CNetUDPConnection;
    friend struct UDPTrace;
    CNetUDPConnector(NetUDPHost&,NetSocket,void* socketEvent,int64_t epoch,
                     const UDPSettings& = {});
    CNetUDPConnection* Add(unsigned state,uint32_t address,uint16_t port);
    void Run();                                                              // 0x4b76a0
    void ReceivePackets();                                                   // 0x4b7940
    void ProcessConnect(uint32_t address,uint16_t port,const UDPPacket&);     // 0x4b8020
    unsigned SendPackets();                                                   // 0x4b8230
    int64_t Now();                                                            // 0x4b7640
    void Wake() { mHost.SignalSocketEvent(mSocketEvent); }
    void Notify() { if (mEvent) mHost.Notify(mEvent); }                       // 0x4b84f0
    struct Datagram {
        UDPPacket::Ptr packet;
        uint32_t address;
        uint16_t port;
    };

    std::shared_ptr<NetUDPWorkerHost> mWorker;
    NetUDPHost& mHost;
    NetSocket mSocket;
    void* mSocketEvent;
    UDPSettings mSettings;
    NetPacketLog mLog;
    mutable std::recursive_mutex mMutex;
    std::weak_ptr<INetNATTraversalProvider> mProvider;
    NetPacketPool<UDPPacket> mPool;
    int64_t mEpoch,mStart,mLast=0;
    bool mStopping=false,mPolling=false,mLogging=true;
    std::deque<Datagram> mOutgoing,mIncoming;
    void* mEvent=nullptr;
    NetHistory mHistory;
    ENetProtocol mProtocol=NETPROTO_UDP;
    std::weak_ptr<INetConnector> mSelf;
    std::list<CNetUDPConnection> mConnections;
};

} // namespace Moho
