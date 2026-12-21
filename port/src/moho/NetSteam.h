#pragma once
#include "NetConnector.h"
#include "NetPacket.h"
#include "NetPacketLog.h"
#include "gpg/MD5.h"
#include "gpg/PipeStream.h"
#include "gpg/ZLibOutputFilterStream.h"
#include <list>
#include <mutex>

namespace Moho {

struct SteamEndpoint {
    uint32_t address;
    uint16_t port;
};

// The platform owns Steam session queries, wake events and the time source.
// The connector owns the per-peer message streams and transport state.
class SteamPeerHost {
public:
    virtual ~SteamPeerHost()=default;
    virtual bool Endpoint(uint64_t peer,SteamEndpoint& result)=0;
    virtual void Wake()=0;
    virtual bool Submit(uint64_t peer,const char* data,unsigned size)=0;
    virtual bool Available(unsigned& size)=0;
    virtual bool Read(uint64_t& peer,char* data,unsigned capacity,unsigned& size)=0;
    virtual void Notify(void* event)=0;
    virtual int64_t Ticks() const;
};

struct SteamSettings {
    int ackDelay=25;                                                          // 0x15277b8
    int sendDelay=25;                                                         // 0x15277bc
    int minRetry=100,maxRetry=1000;
    int maxSendRate=4096,maxBacklog=4096;
    int compression=1;                                                        // 0x15277d0
    float retryScale=1.0f;
    int retryExtra=25;
    NetPacketLogHost* packetLog=nullptr;
};

struct SteamWorkerHost;
class SteamSessionCallback;
class CNetSteamConnector;
class CNetSteamConnection final : public INetConnection {
public:
    CNetSteamConnection(CNetSteamConnector&,unsigned state,uint64_t id);       // 0x4a9830
    ~CNetSteamConnection();                                                   // 0x4a9d00
    uint32_t Address() const override;                                        // 0x4ae890
    uint16_t Port() const override;                                           // 0x4ae8d0
    float Latency() const override;                                           // 0x4acaa0
    float LastReceiveAge() const override;                                    // 0x4acaf0
    void Send(const CMessage&) override;                                      // 0x4ac820
    void CloseSend() override;                                                // 0x4ac9a0
    std::string AddressString() const override { return {}; }                  // 0x4aca70
    void Disconnect() override;                                               // 0x4acbd0
    uint64_t SteamId() const override { return mId; }                           // 0x4a96a0

private:
    friend class CNetSteamConnector;
    friend struct SteamTrace;
    void FlushInput();                                                        // 0x4ab170
    void DispatchInput();                                                     // 0x4ab280
    int64_t RetryDelay(int tries) const;                                      // 0x4aba70
    int WaitFor(int64_t deadline) const;                                      // 0x4abaf0
    void Acknowledge(uint16_t sequence,int64_t time);                          // 0x4abb20

    int Backlog(int64_t now);                                                // 0x4abb60
    bool Ready(int64_t now);                                                  // 0x4ac050
    SteamPacket::Ptr Packet(uint8_t type,unsigned size,bool window);           // 0x4ac480
    SteamPacket::Ptr Handshake(bool answer);                                  // 0x4ac140, 0x4ac200
    SteamPacket::Ptr DataPacket();                                            // 0x4ac2d0
    void Transmit(SteamPacket::Ptr);                                          // 0x4ac520
    int SendData();                                                           // 0x4abc00

    bool ProcessConnect(const SteamPacket&);                                  // 0x4a9f40
    void ProcessAnswer(const SteamPacket&);                                   // 0x4aa170
    void Establish();                                                         // 0x4aa4b0
    bool ProcessHeader(const SteamPacket&);                                   // 0x4aa680
    void ProcessData(SteamPacket::Ptr&);                                      // 0x4aa920
    void ProcessControl(const SteamPacket&);                                  // 0x4aaef0..0x4ab03f
    void MeasureLatency(const SteamPacket&);                                  // 0x4ab0a0
    void CloseInput();
    void RemoteHeader(const SteamPacket&);
    void DrainEarly();
    void Dump();                                                              // 0x4ab530

    CNetSteamConnector& mOwner;                                               // +418
    uint64_t mId;
    int mSendCompression=0,mReceiveCompression=0;
    unsigned mState;
    int64_t mLastSend=0;                                                      // +430
    int mBacklog=0;                                                           // +438
    int64_t mLastReceive=0,mLastActivity=0;                                   // +440
    int mPingInterval=2000000;                                                // +450
    std::array<char,32> mNonce{},mPeerNonce{};                                // +454, +474
    int64_t mRemoteTimestamp=0;                                               // +498
    uint16_t mNextSequence=1,mAckSequence=0;                                  // +4a0
    int64_t mDeadline=0;                                                      // +4a8
    uint16_t mDataSequence=0,mRemoteExpected=0,mExpected=0;                    // +4b0
    gpg::PipeStream mOutput;                                                  // +4b8
    std::unique_ptr<gpg::ZLibOutputFilterStream> mEncoder;
    bool mDirty=false;
    unsigned mBuffered=0;
    bool mClosed=false,mSentEnd=false;                                       // +518
    std::list<SteamPacket::Ptr> mUnacked;                                     // +51c
    struct Sample { uint16_t sequence; int64_t time; };
    std::array<Sample,128> mSent{};                                           // +528
    NetLatencyWindow mSamples;                                                // +d28
    float mLatency=0;                                                         // +d98
    std::list<SteamPacket::Ptr> mEarly;                                       // +d9c
    uint32_t mReceiveMask=0;                                                  // +da4
    gpg::PipeStream mInput;                                                   // +da8
    std::unique_ptr<gpg::ZLibOutputFilterStream> mDecoder;
    bool mInputClosed=false,mEnd=false;
    CMessageReader mReader;                                                   // +e08
    bool mDisconnected=false,mRemove=false;                                   // +e60
    uint64_t mWritten=0,mSentBytes=0,mReceivedBytes=0,mRead=0;                // +e68
    gpg::MD5Context mWriteDigest{},mSendDigest{},mReceiveDigest{},mReadDigest{};
};

class CNetSteamConnector : public INetConnector {
public:
    // The worker owns the connector until Release finishes draining peers.
    static CNetSteamConnector* Create(std::shared_ptr<SteamWorkerHost>,
                                      const SteamSettings& = {});             // 0x4ae830
    ~CNetSteamConnector() override;                                            // 0x4ad0d0
    void Release() override;                                                  // 0x4ad230
    ENetProtocol Protocol() const override { return NETPROTO_SteamWorks; }      // 0x4a97a0
    uint16_t LocalPort() const override { return 0; }                           // 0x4adf90
    CNetSteamConnection* Connect(uint64_t) override;                           // 0x4ae080
    INetConnection* Connect(uint32_t,uint16_t) override { return nullptr; }     // 0x4a97b0
    bool Pending(uint64_t&) override;                                         // 0x4ae1e0
    bool Pending(uint32_t&,uint16_t&) override { return false; }               // 0x4a97c0
    INetConnection* Accept(uint64_t id) override { return Connect(id); }        // 0x4ae300
    INetConnection* Accept(uint32_t,uint16_t) override { return nullptr; }      // 0x4a97d0
    void Reject(uint64_t) override;                                           // 0x4ae320
    void Reject(uint32_t,uint16_t) override {}                                 // 0x4a97e0
    void Send(const CMessage&,INetConnection*) override;                       // 0x4adfa0
    void Poll() override;                                                     // 0x4ae410
    void Dispatch() override;                                                 // 0x4ae510
    void Dump() override;                                                     // 0x4ae640
    void SetEvent(void* event) override;                                      // 0x4ae740
    NetStats GetStats(int milliseconds) override;                             // 0x4ae790
    std::weak_ptr<INetConnector> Self() const override { return mSelf; }        // 0x4a97f0

protected:
    friend class CNetSteamConnection;
    friend class SteamSessionCallback;
    friend struct SteamTrace;
    CNetSteamConnector(SteamPeerHost&,int64_t epochMicros,const SteamSettings& = {});
    CNetSteamConnection* Add(unsigned state,uint64_t id);                      // 0x4a96e0
    int64_t Now();                                                            // 0x4ad3e0
    void ReceivePackets();                                                    // 0x4ad6f0
    void ProcessConnect(uint64_t id,const SteamPacket&);                      // 0x4adad0
    unsigned SendPackets();                                                   // 0x4adc60
    void Notify() { if (mEvent) mHost.Notify(mEvent); }                        // 0x4add60
    void Record(unsigned direction,uint64_t time,int bytes) {
        mHistory.Record(direction,time,bytes);                                 // 0x4a9770
    }

    CNetSteamConnector(SteamPeerHost&,const SteamSettings&);
    void RegisterCallbacks();
    void UnregisterCallbacks() noexcept;
    void SessionRequest(uint64_t);                                            // 0x4ae910
    void SessionFailed(uint64_t,uint8_t);                                     // 0x4aea60
    void ProcessFailure(uint64_t,uint8_t);                                    // 0x4ae950
    void Run();                                                               // 0x4ad440

    SteamPeerHost& mHost;
    std::shared_ptr<SteamWorkerHost> mWorker;
    std::unique_ptr<SteamSessionCallback> mRequest,mFailure;
    SteamSettings mSettings;
    std::recursive_mutex mMutex;
    int64_t mEpoch=0,mStart=0,mLast=0;
    bool mStopping=false,mPolling=false,mLogging=true;
    void* mEvent=nullptr;
    NetHistory mHistory;
    NetPacketLog mPacketLog;                                                  // 0x4add70
    std::weak_ptr<INetConnector> mSelf;
    NetPacketPool<SteamPacket> mPool;                                          // 0x4ad380
    std::list<CNetSteamConnection> mConnections;
};

} // namespace Moho
