#pragma once
#include "../src/moho/NetUDP.h"
#include "gpg/Time.h"
#include "udp_fixture.h"
#include "udpreceive_fixture.h"
#include "udp_log_native.h"

namespace Moho {
struct UDPTrace {
    using Connector=CNetUDPConnector;
    using Peer=CNetUDPConnection;
    static Peer* Incoming(Connector& c,uint32_t ip,uint16_t port) { return c.Add(0,ip,port); }
    static void Protocol(Connector& c,unsigned protocol) { c.mProtocol=ENetProtocol(protocol); }
    static void Inspect(Peer* p) {
        using namespace udp;
        Show('s',p->Address(),U(p->Port()),p->SteamId(),p->mState,U(p->mSendCompression),
             U(p->mAckSequence),p->mDeadline,p->mBuffered,U(p->mClosed),U(p->mDisconnected),
             U(p->mEnd),p->mWritten,p->mRead,p->mSent[0].time,p->mSent[127].time);
        gpg::MD5Digest digest{};
        for (auto* d:{&p->mWriteDigest,&p->mReadDigest}) {
            d->Final(digest.data());
            Show('h',digest);
        }
    }
    static void Timing(Peer* p,uint64_t received,float latency,int tries,uint16_t seq) {
        using namespace udp;
        p->mLastReceive=int64_t(received);
        p->mLatency=latency;
        p->mBacklog=2100;
        p->mLastSend=epoch;
        auto age=p->LastReceiveAge();
        p->Acknowledge(seq,int64_t(received));
        auto wait=p->WaitFor(int64_t(received));
        auto backlog=p->Backlog(int64_t(received));
        Show('t',p->Latency(),age,p->RetryDelay(tries),wait,backlog,p->mBacklog,p->mOwner.mLast);
    }
    static void Setup(Peer* p,const udp::Control& c) {
        p->mState=c.state;
        p->mNextSequence=uint16_t(c.sequence);
        p->mDataSequence=uint16_t(c.dataSequence);
        p->mRemoteExpected=uint16_t(c.remoteExpected);
        p->mExpected=uint16_t(c.expected);
        p->mReceiveMask=c.mask;
        p->mAckSequence=uint16_t(c.ack);
        p->mLastSend=int64_t(c.send);
        p->mLastReceive=int64_t(c.receive);
        p->mLastActivity=int64_t(c.activity);
        p->mDeadline=int64_t(c.deadline);
        std::memcpy(p->mNonce.data(),c.nonces.data(),32);
        std::memcpy(p->mPeerNonce.data(),c.nonces.data()+32,32);
    }
    static void Step(Peer* p) {
        using namespace udp;
        auto wait=p->SendData();
        Show('j',wait,p->mState,U(p->mNextSequence),U(p->mDataSequence),U(p->mAckSequence),
             p->mLastSend,p->mLastActivity,p->mDeadline,p->mBuffered,U(p->mDirty),
             U(p->mSentEnd),U(p->mRemove),U(p->mInputClosed),p->mBacklog,p->mSentBytes,
             p->mOwner.mPool.Size(),p->mOwner.mLast);
        for (auto& packet:p->mUnacked)
            Show('u',packet->time,packet->tries,U(packet->DataNumber()),U(packet->Sequence()));
        gpg::MD5Digest value{};
        p->mSendDigest.Final(value.data());
        Show('H',value);
    }
    static unsigned Service(Connector& c) {
        auto delay=c.SendPackets();
        udp::Show('d',delay,c.mPool.Size(),c.mLast);
        return delay;
    }
    static void Window(Peer* p) {
        using namespace udp;
        auto& ring=p->mLatencies;
        Show('D',p->mState,p->mReceiveCompression,p->mLastReceive,p->mHandshakeTime,
             U(p->mExpected),U(p->mRemoteExpected),p->mReceiveMask,p->mReceivedBytes,
             U(p->mInputClosed),U(bool(p->mDecoder)),p->mAckSequence+0u,p->mDeadline,p->mLatency,
             ring.BeginIndex(),ring.EndIndex(),ring.Size() ? ring.Jitter(p->mLatency) : 0.f);
        Bytes(p->mPeerNonce.data(),32);
        for (const auto& packet:p->mEarly) Show('E',U(packet->DataNumber()),U(packet->Sequence()));
        for (const auto& packet:p->mUnacked) Show('U',U(packet->DataNumber()),U(packet->Sequence()));
        gpg::MD5Digest value{};
        p->mReceiveDigest.Final(value.data());
        Show('R',value);
    }
    static void Error(CNetUDPConnector& owner,unsigned mode) {
        auto p=owner.Add(3,0x61+mode,45);
        p->mReceiveCompression=1;
        p->mDecoder=std::make_unique<gpg::ZLibOutputFilterStream>(
            p->mInput,gpg::ZLibOutputFilterStream::Inflate);
        auto packet=owner.mPool.Allocate();
        auto n=mode ? 1u : 1100u;
        auto bytes=udp::Wire(4,1,0,std::string(n,char(0xff)));
        packet->size=unsigned(bytes.size());
        std::memcpy(packet->bytes.data(),bytes.data(),bytes.size());
        p->ProcessData(packet);
        if (mode==1) {
            packet=owner.mPool.Allocate();
            auto end=udp::Wire(4,2,1);
            packet->size=unsigned(end.size());
            std::memcpy(packet->bytes.data(),end.data(),end.size());
            p->ProcessData(packet);
        } else if (mode==2) {
            UDPPacket close;
            close.bytes[0]=UDPPacket::Disconnect;
            p->ProcessControl(close);
        }
        UDP_CHECK(p->mState==5 && p->mInputClosed);
        udp::Show('X',mode,p->mState);
    }
    static void FillPool(Connector& c) {
        for (unsigned i=0;i<24;++i) c.mPool.Recycle(std::make_unique<UDPPacket>());
        udp::Show('F',c.mPool.Size());
    }
    static void Input(Peer* peer,const char* bytes,unsigned n,bool end) {
        if (n) peer->mInput.WriteBlock(bytes,n);
        if (end) peer->mInput.VirtClose(gpg::Stream::ModeSend);
    }
    static void Drain(Peer* peer) {
        std::vector<char> bytes(16384);
        unsigned count=peer->mOutput.VirtReadNonBlocking(bytes.data(),unsigned(bytes.size()));
        udp::Bytes(bytes.data(),count);
    }
    static void Nat(Connector& c,bool live,bool pump=false) {
        using namespace udp;
        struct Provider final : INetNATTraversalProvider {
            void Register(uint16_t,const std::weak_ptr<INetNATTraversalHandler>&) override {
                std::abort();
            }
            void OnDatagram(uint16_t local,U address,uint16_t port,const char* data,U count) override {
                Show('n',U(local),address,U(port));
                Bytes(data,count);
            }
        };
        auto provider=std::make_shared<Provider>();
        c.mProvider=provider;
        if (!live) provider.reset();
        if (pump) {
            c.ReceivePackets();
            Show('I',position,notices,c.mPool.Size(),c.mLast,U(c.mIncoming.size()));
            if (live) c.Poll();
            c.mProvider.reset();
            AfterInbound();
            return;
        }
        for (U i=0;i<3;++i) {
            auto p=c.mPool.Allocate();
            p->size=1+i;
            std::memcpy(p->bytes.data(),"\x08xy",1+i);
            c.mIncoming.push_back({std::move(p),0x12345678u+i,uint16_t(i*567)});
        }
        c.Poll();
        c.Notify();
        Show('N',c.mPool.Size(),U(c.mIncoming.size()));
        c.mProvider.reset();
    }
    static void Decoder(Connector& c) {
        using namespace udp;
        auto* p=c.Add(3,0x04030201,171);
        p->mDecoder=std::make_unique<gpg::ZLibOutputFilterStream>(
            p->mInput,gpg::ZLibOutputFilterStream::Inflate);
        p->mDecoder->WriteBlock("bad input",9);
        p->FlushInput();
        UDP_CHECK(p->mInputClosed && p->mState==5 && p->mInput.AtEnd());
    }
    static void Outgoing(Connector& c) {
        udp::Show('q',unsigned(c.mOutgoing.size()));
        for (auto& d:c.mOutgoing) {
            udp::Show('i',d.address,unsigned(d.port));
            udp::Bytes(d.packet->bytes.data(),d.packet->size);
        }
    }
    static void Stats(Connector& c,int n) {
        for (unsigned i=0;i<5;++i) c.mHistory.Record(i&1,udp::epoch+i*100,int(i*83));
        auto s=c.GetStats(n);
        udp::Show('w',s.begin,s.end,unsigned(s.entries.size()));
        for (auto& item:s.entries) udp::Show('r',item.direction,item.time,item.bytes);
    }
};
} // namespace Moho

namespace udp {
using namespace Moho;
using Peer=CNetUDPConnection*;
inline struct Host final : NetUDPHost {
    int64_t Ticks() const override { return int64_t(ticks); }
    void Log(const char* text) override { Logging(text); }
    bool SignalSocketEvent(void* event) override {
        UDP_CHECK(uintptr_t(event)==wakeEvent);
        ++wakes;
        return true;
    }
    bool Notify(void* event) override {
        UDP_CHECK(uintptr_t(event)==appEvent);
        ++notices;
        return true;
    }
    int SocketName(NetSocket s,U& ip,uint16_t& port) override {
        UDP_CHECK(s==socketKey);
        ip=0;
        port=localPort;
        return 0;
    }
    int LastError() override { return receiveError; }
    int Startup(uint16_t) override { std::abort(); }
    NetSocket Socket(int,int,int) override { std::abort(); }
    int Nonblocking(NetSocket,bool) override { std::abort(); }
    int Broadcast(NetSocket,bool) override { std::abort(); }
    int Bind(NetSocket,U,uint16_t) override { std::abort(); }
    int Close(NetSocket) override { std::abort(); }
    int EventSelect(NetSocket,void*,int) override { std::abort(); }
    void* CreateSocketEvent() override { std::abort(); }
    bool ResetSocketEvent(void*) override { std::abort(); }
    bool CloseSocketEvent(void*) override { std::abort(); }
    int SendTo(NetSocket s,const char* bytes,int n,U ip,uint16_t port) override {
        return Submit(U(s),bytes,n,ip,port);
    }
    int ReceiveFrom(NetSocket s,char* data,int n,U& ip,uint16_t& port) override {
        return ReadInbound(U(s),data,n,ip,port);
    }
} host;
struct Connector final : CNetUDPConnector {
    using CNetUDPConnector::SendPackets;
    using CNetUDPConnector::ReceivePackets;
    explicit Connector(const UDPSettings& settings)
        : CNetUDPConnector(host,socketKey,reinterpret_cast<void*>(wakeEvent),epoch,settings) {}
    void Release() override { std::abort(); }
};
inline struct Receiver final : IMessageReceiver {
    void Receive(CMessage& msg,CMessageDispatcher&) override { Received(msg.Data(),msg.Size()); }
} receiver;
inline std::unique_ptr<Connector> owner;
inline void Begin(unsigned protocol,int compression,int ack,int delay,bool debug=false,bool log=false) {
    udp::protocol=protocol;
    Reset();
    gpg::time::gFrequency=1000000;
    gpg::time::gSecondsPerTick=1.e-6f;
    UDPSettings settings;
    settings.ackDelay=ack;
    settings.sendDelay=delay;
    settings.compression=compression;
    settings.debug=debug;
    settings.packetLog=log?&logHost:nullptr;
    owner=std::make_unique<Connector>(settings);
    UDPTrace::Protocol(*owner,protocol);
}
inline void Basic() {
    Q id=0xabcde1234567890ULL;
    UDP_CHECK(!owner->Connect(id) && !owner->Accept(id) && !owner->Pending(id));
    owner->Reject(id);
    owner->SetEvent(reinterpret_cast<void*>(appEvent));
    auto port=owner->LocalPort();
    Show('B',unsigned(owner->Protocol()),U(port),id,U(owner->Self().expired()));
}
inline Peer Incoming(U ip,uint16_t port) { return UDPTrace::Incoming(*owner,ip,port); }
inline Peer Connect(U ip,uint16_t port,bool accept=false) {
    return accept ? owner->Accept(ip,port) : owner->Connect(ip,port);
}
inline void Reject(U ip,uint16_t port) { owner->Reject(ip,port); }
inline void Pending() {
    U ip=0x12347890;
    uint16_t port=0x4321;
    auto result=owner->Pending(ip,port);
    Show('p',U(result),ip,U(port));
}
inline void Setup(Peer p,const Control& c) { UDPTrace::Setup(p,c); }
inline void Step(Peer p) { UDPTrace::Step(p); }
inline void Service() { UDPTrace::Service(*owner); }
inline void FillPool() { UDPTrace::FillPool(*owner); }
inline void Inspect(Peer p) { UDPTrace::Inspect(p); }
inline void Register(Peer p) { p->Register(0,256,receiver); }
inline void Timing(Peer p,Q t,float latency,int tries,uint16_t seq) {
    UDPTrace::Timing(p,t,latency,tries,seq);
}
inline void Send(Peer p,U type,const std::string& data) {
    CMessage m(uint8_t(type),U(data.size()));
    std::memcpy(m.Payload(),data.data(),data.size());
    owner->Send(m,p);
    p->Send(m);
}
inline void Close(Peer p) { p->CloseSend(); }
inline void Disconnect(Peer p) { p->Disconnect(); }
inline void Poll() { owner->Poll(); }
inline void Dispatch() { owner->Dispatch(); }
inline void Input(Peer p,const char* bytes,U n,bool end) { UDPTrace::Input(p,bytes,n,end); }
inline void Drain(Peer p) { UDPTrace::Drain(p); }
inline void Stats(int n) { UDPTrace::Stats(*owner,n); }
inline void Queue(const std::string& payload,unsigned count) {
    NetDatagram d;
    d.resize(160,0);
    owner->Prepare(d);
    UDP_CHECK(d.size()==1 && d[0]==8 && d.capacity()==64);
    d.InsertRange(d.end(),payload.data(),payload.data()+payload.size());
    for (unsigned i=0;i<count;++i) owner->Queue(0x76543210u+i,uint16_t(i),d.begin(),unsigned(d.size()));
    UDPTrace::Outgoing(*owner);
}
inline void Window(Peer p) { UDPTrace::Window(p); }
inline void ReceiveFailure(U mode) { UDPTrace::Error(*owner,mode); }
inline void Pump(bool live=false) { UDPTrace::Nat(*owner,live,true); }
inline void Decoder() { UDPTrace::Decoder(*owner); }
inline void Nat(bool live) { UDPTrace::Nat(*owner,live); }
inline void Finish() { owner.reset(); Done(); }
} // namespace udp
