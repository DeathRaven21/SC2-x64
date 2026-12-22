#pragma once
#include "Client.h"
#include "NetConnector.h"
#include "gpg/Time.h"
#include "gpg/MemBuffer.h"
#include <mutex>

namespace Moho {

class CReplayClient;

struct IClientEvents {                                                       // IClientMgrUIInterface
    virtual void OnDisconnected(IClient&) {}                                // 0xa80c40
    virtual void OnEjectRequest(IClient&,IClient&) {}                       // 0xa80c50
    virtual void OnPayload(IClient&,const gpg::MemBuffer<const char>&) {}    // 0xa80c60
    virtual void OnGameSpeed(IClient&,int) {}                                // 0xa80c70
    virtual void OnWait(const ClientWait&) {}                                // 0xa80c80
    virtual void OnResume() {}                                               // 0xa80c90
protected:
    ~IClientEvents()=default;
};

class IClientManager : public CMessageDispatcher {
public:
    virtual ~IClientManager()=default;                                        // 0x5db0a0
    virtual CLocalClient* AddLocal(const char*,unsigned,unsigned,unsigned)=0;
    virtual CNetClient* AddNet(const char*,unsigned,unsigned,unsigned,INetConnection&)=0;
    virtual CReplayClient* AddReplay(std::unique_ptr<gpg::Stream>,const BVIntSet&)=0;
    virtual CNullClient* AddNull(const char*,unsigned,unsigned,unsigned)=0;
    virtual std::weak_ptr<INetConnector> Connector() const=0;
    virtual unsigned ClientCount() const=0;
    virtual CClientBase* Client(unsigned) const=0;
    virtual CClientBase* FindClient(unsigned id) const=0;
    virtual CClientBase* LocalClient() const=0;
    virtual void SetEvents(IClientEvents*)=0;
    virtual void Ready()=0;
    virtual bool EveryoneReady() const=0;
    virtual void RequestGameSpeed(int)=0;
    virtual int EffectiveGameSpeed() const=0;
    virtual int GameSpeed() const=0;
    virtual void SetSpeedLimit(int)=0;
    virtual void Broadcast(const CMessage&)=0;
    virtual void Poll()=0;
    virtual void SetEvent(void*)=0;
    virtual ClientBeat PartiallyQueuedBeat() const=0;
    virtual ClientBeat AvailableBeat() const=0;
    virtual void DispatchBeat(ClientBeat)=0;
    virtual NetStats GetStats(int durationMs) const=0;
    virtual ClientWait WaitStatus() const=0;
    virtual void Dump() const=0;
    virtual void NotifyLocal()=0;
    virtual void EjectOthers()=0;
    virtual bool CheckTimeouts()=0;
};

class CClientManagerImpl : public IClientManager {
public:
    CClientManagerImpl(unsigned count,int speed,bool allowChanges,
                       std::weak_ptr<INetConnector> connector={});              // 0x5ddb20
    ~CClientManagerImpl() override;                                           // 0x5ddd60
    CLocalClient* AddLocal(const char*,unsigned index,unsigned id,unsigned source) override;
    CNetClient* AddNet(const char*,unsigned index,unsigned id,unsigned source,INetConnection&) override;
    CReplayClient* AddReplay(std::unique_ptr<gpg::Stream>,const BVIntSet&) override;
    CNullClient* AddNull(const char*,unsigned index,unsigned id,unsigned source) override;
    std::weak_ptr<INetConnector> Connector() const override { return mConnector; }
    unsigned ClientCount() const override { return unsigned(mClients.size()); }
    CClientBase* Client(unsigned index) const override;
    CClientBase* FindClient(unsigned id) const override;
    CClientBase* LocalClient() const override { return mLocal; }
    void SetEvents(IClientEvents* events) override { mEvents=events; }
    void Ready() override;
    bool EveryoneReady() const override;
    void RequestGameSpeed(int) override;
    int EffectiveGameSpeed() const override;
    int GameSpeed() const override;
    void SetSpeedLimit(int) override;
    void Broadcast(const CMessage&) override;
    void Poll() override;
    void SetEvent(void*) override;
    ClientBeat PartiallyQueuedBeat() const override;
    ClientBeat AvailableBeat() const override;
    void DispatchBeat(ClientBeat) override;
    NetStats GetStats(int) const override;
    ClientWait WaitStatus() const override;

    void ResetAck(unsigned);
    void Received(unsigned index,ClientBeat);                                // 0x5de990
    bool AwaitingRemote() const;                                            // 0x5dea80
    void Dump() const override;                                              // 0x5e0180
    bool CheckTimeouts() override;                                           // 0x5dfd80
    void NotifyLocal() override;                                                      // 0x5dfbd0
    void EjectOthers() override;                                                      // 0x5dfc50
    void ApplyGameSpeed(CClientBase&,int clock,int speed);
    void Eject(CClientBase&,ClientBeat);
    void RequestEject(CClientBase& from,unsigned target,ClientBeat);
    bool AnyQueued(ClientBeat) const;
    bool AllQueued(ClientBeat) const;
    bool AllAcknowledged(ClientBeat) const;
    void Record(unsigned direction,int bytes);
    void Wake() const;
    std::int64_t Timestamp();
    static unsigned CountAckBits(unsigned mask);

    mutable std::recursive_mutex mMutex;
    IClientEvents* mEvents=nullptr;
    std::vector<std::unique_ptr<CClientBase>> mClients;
    std::weak_ptr<INetConnector> mConnector;
    CClientBase* mLocal=nullptr;
    unsigned mAckMask=0;
    std::vector<ClientBeat> mAckBeats;
    ClientBeat mLatestRemote=0;
    gpg::time::Timer mAckTimer;
    bool mAckPending=false;
    std::int64_t mEpochMicros;
    gpg::time::Timer mTimestampTimer;
    std::int64_t mLastTimestamp=0;
    bool mWeAreReady=false,mEveryoneIsReady=false;
    ClientBeat mDispatchedBeat=0,mAvailableBeat=0;
    ClientBeat mFullyQueuedBeat=0,mPartiallyQueuedBeat=0;
    int mGameSpeedClock=0;
    unsigned mGameSpeedRequester=0;
    int mGameSpeed;
    bool mAllowChanges;
    void* mEvent=nullptr;
    gpg::time::Timer mHistoryTimer;
    NetHistory mHistory;
    gpg::PipeStream mPipe;
    unsigned mCommandSource=255;
    bool mPolling=false;
    gpg::time::Timer mWaitTimer;
    float mWaitReported=0;
    inline static unsigned mLastDisconnectedId=0;                           // 0x18f20fc
};

std::unique_ptr<IClientManager> CreateClientManager(unsigned count,int speed,bool allowChanges,
                                                    std::weak_ptr<INetConnector> connector={});
} // namespace Moho
