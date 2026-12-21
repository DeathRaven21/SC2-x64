#pragma once
#include "BVIntSet.h"
#include "Message.h"
#include "gpg/PipeStream.h"
#include <vector>

namespace Moho {

using ClientBeat = std::uint32_t;

// The comparison is the sign of a 32-bit subtraction, even across a wrap.
// Beats exactly half a cycle apart retain the original asymmetric tests.
inline bool BeatBefore(ClientBeat a,ClientBeat b) { return (a-b)>>31; }
inline bool BeatAfter(ClientBeat a,ClientBeat b) { return a!=b && !BeatBefore(a,b); }

struct ClientWait {
    enum Reason : unsigned { Nothing, Readiness, Data, Ack };
    Reason mReason=Nothing;
    ClientBeat mBeat=0;
    BVIntSet mClients;
    float mMilliseconds=0;
    std::string ToString() const;                                             // 0x5db130
};

class CClientManagerImpl;
class IClient {
public:
    IClient(const char* name,unsigned index,unsigned id);                       // 0x5db020
    IClient(const IClient&)=delete;
    IClient& operator=(const IClient&)=delete;
    virtual const BVIntSet& ValidCommandSources() const=0;
    virtual bool Active() const=0;
    virtual float Latency() const=0;
    virtual float LastReceiveAge() const=0;
    virtual const std::vector<ClientBeat>& LatestAckReceived() const=0;
    virtual ClientBeat LatestBeatDispatchedRemote() const=0;
    virtual ClientBeat AvailableBeatRemote() const=0;
    virtual void Send(const CMessage&)=0;
    virtual void SendPayload(const void*,unsigned)=0;
    virtual ClientBeat QueuedBeat() const=0;
    virtual void Eject()=0;
    virtual void EjectRequesters(gpg::fastvector<IClient*>&) const=0;
    virtual int SpeedLimit() const=0;
    virtual INetConnection* Connection() const=0;
    virtual ~IClient()=default;                                               // 0x5db070
    const std::string mNickname;
    const unsigned mIndex,mId;
};

struct EjectRequest {
    IClient* mRequester;
    ClientBeat mAfterBeat;
};

class CClientBase : public IClient {
public:
    CClientBase(CClientManagerImpl&,const char*,unsigned index,unsigned id,
                const BVIntSet& sources,unsigned commandSource);               // 0x5db800
    ~CClientBase() override=default;                                          // 0x5db910
    const BVIntSet& ValidCommandSources() const override { return mValidCommandSources; }
    bool Active() const override;                                             // 0x5dc3e0
    const std::vector<ClientBeat>& LatestAckReceived() const override;        // 0x5dc520
    ClientBeat LatestBeatDispatchedRemote() const override;                   // 0x5dc570
    ClientBeat AvailableBeatRemote() const override;                          // 0x5dc5c0
    void SendPayload(const void*,unsigned) override;                          // 0x5dc430
    ClientBeat QueuedBeat() const override;                                   // 0x5dc4d0
    void Eject() override;                                                    // 0x5dc610
    void EjectRequesters(gpg::fastvector<IClient*>&) const override;          // 0x5dc7c0
    int SpeedLimit() const override;                                          // 0x5dc960
    virtual void OnEject() {}                                                 // 0x5db390
    virtual void Dump() const=0;
    virtual void AfterPoll() {}
    void Process(const CMessage&);                                          // 0x5db9c0
    void DispatchUntil(ClientBeat,unsigned& source,gpg::Stream&);            // 0x5dbfd0
    void DumpFields() const;                                                 // 0x5dc9b0

    // The manager owns all clients, and holds its recursive lock across
    // updates that involve the request lists and acknowledgement matrix.
    bool HasAcks(ClientBeat) const;                                           // 0x5dbe70
    bool HasQueued(ClientBeat beat) const;                                    // 0x5dbf00
    void RequestEject(IClient& requester,ClientBeat after);                   // 0x5dc6b0
    ClientBeat EjectBeat() const;                                             // 0x5dc770
    void RemoveRequester(const IClient&);                                     // 0x5dc8f0
    CClientManagerImpl& mManager;
    BVIntSet mValidCommandSources;
    unsigned mCommandSource;
    bool mReady=false;
    mutable gpg::PipeStream mPipe;
    ClientBeat mQueuedBeat=0,mDispatchedBeat=0,mAvailableBeatRemote=0;
    std::vector<ClientBeat> mLatestAckReceived;
    ClientBeat mLatestBeatDispatchedRemote=0;
    bool mEjectPending=false,mEjected=false;
    std::vector<EjectRequest> mEjectRequests;
    int mSpeedLimit=10;
};

class CNullClient final : public CClientBase {
public:
    using CClientBase::CClientBase;                                           // 0x5db3c0
    float Latency() const override { return 0; }                              // 0x5db3f0
    float LastReceiveAge() const override { return 0; }                       // 0x5db400
    void Send(const CMessage&) override {}                                    // 0x5db410
    INetConnection* Connection() const override { return nullptr; }            // 0x5db420
    void Dump() const override;                                              // 0x5dcd40
};

class CLocalClient final : public CClientBase {
public:
    using CClientBase::CClientBase;                                          // 0x5db460
    float Latency() const override { return 0; }                             // 0x5db490
    float LastReceiveAge() const override { return 0; }                      // 0x5db4a0
    void Send(const CMessage&) override;                                     // 0x5dcd60
    INetConnection* Connection() const override { return nullptr; }           // 0x5db4b0
    void Dump() const override;                                              // 0x5dce00
};

class CNetClient final : public CClientBase, public IMessageReceiver {
public:
    CNetClient(CClientManagerImpl&,const char* name,unsigned index,unsigned id,
               const BVIntSet& valid,unsigned source,INetConnection&);        // 0x5db620
    float Latency() const override;                                           // 0x5dd800
    float LastReceiveAge() const override;                                    // 0x5dd8a0
    void Send(const CMessage&) override;                                      // 0x5dd940
    INetConnection* Connection() const override { return mConnection; }        // 0x5db6e0
    void OnEject() override;                                                  // 0x5dda10
    void Dump() const override;                                              // 0x5dda40
    void Receive(CMessage&,CMessageDispatcher&) override;                     // 0x5dda60
private:
    INetConnection* mConnection;
};

} // namespace Moho
