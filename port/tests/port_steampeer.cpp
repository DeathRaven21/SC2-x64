#include "../src/moho/NetSteam.h"
#include "gpg/Time.h"
#include "gpg/Log.h"
#include "steampeer_fixture.h"
#include <fcntl.h>
#include <io.h>

namespace Moho {
struct SteamTrace {
    using Peer=CNetSteamConnection;
    static Peer* Incoming(CNetSteamConnector& owner,uint64_t id) { return owner.Add(0,id); }
    static void Timing(Peer* p,uint64_t receive,float latency,int tries,uint16_t seq,bool ack) {
        p->mLatency=latency;
        p->mLastReceive=int64_t(receive);
        auto age=p->LastReceiveAge();
        if (ack) p->Acknowledge(seq,int64_t(receive));
        auto wait=p->WaitFor(int64_t(receive));
        peers::Show('t',p->Latency(),age,p->RetryDelay(tries),wait,p->mOwner.mLast);
    }
    static void Inspect(Peer* p) {
        using namespace peers;
        Show('s',p->SteamId(),U(p->mState),U(p->mSendCompression),U(p->mAckSequence),p->mDeadline,
             p->mBuffered,U(p->mClosed),U(p->mDisconnected),U(p->mEnd),p->mWritten,p->mRead,
             p->mSent[0].time,p->mSent[127].time);
        gpg::MD5Digest value{};
        for (auto* digest:{&p->mWriteDigest,&p->mReadDigest}) {
            digest->Final(value.data());
            Show('h',value);
        }
    }
    static void Drain(Peer* p) {
        std::vector<char> data(16384);
        unsigned n=p->mOutput.VirtReadNonBlocking(data.data(),unsigned(data.size()));
        peers::Data(data.data(),n);
    }
    static void Input(Peer* p,const char* data,unsigned n,bool close) {
        if (n) p->mInput.WriteBlock(data,n);
        if (close) p->mInput.VirtClose(gpg::Stream::ModeSend);
    }
    static void Setup(Peer* p,const peers::Control& c) {
        p->mState=c.state;
        p->mNextSequence=uint16_t(c.sequence);
        p->mDataSequence=uint16_t(c.dataSequence);
        p->mRemoteExpected=uint16_t(c.remoteExpected);
        p->mExpected=uint16_t(c.expected);
        p->mReceiveMask=c.mask;
        p->mAckSequence=uint16_t(c.ack);
        p->mLastSend=c.send;
        p->mLastReceive=c.receive;
        p->mLastActivity=c.activity;
        p->mDeadline=c.deadline;
        std::memcpy(p->mNonce.data(),c.nonces.data(),32);
        std::memcpy(p->mPeerNonce.data(),c.nonces.data()+32,32);
    }
    static void Step(Peer* p) {
        using namespace peers;
        int wait=p->SendData();
        Show('j',wait,p->mState,U(p->mNextSequence),U(p->mDataSequence),U(p->mAckSequence),
             p->mLastSend,p->mLastActivity,p->mDeadline,p->mBuffered,U(p->mDirty),U(p->mSentEnd),
             U(p->mRemove),U(p->mInputClosed),p->mBacklog,p->mSentBytes,p->mOwner.mPool.Size(),
             p->mOwner.mLast);
        for (auto& packet:p->mUnacked)
            Show('u',packet->time,packet->tries,U(packet->DataNumber()),U(packet->Sequence()));
        gpg::MD5Digest value{};
        p->mSendDigest.Final(value.data());
        Show('H',value);
    }
    static void Receive(CNetSteamConnector& owner) {
        owner.ReceivePackets();
        peers::Show('I',peers::position,peers::notifications,owner.mPool.Size(),owner.mLast);
    }
    static void Service(CNetSteamConnector& owner) {
        auto wait=owner.SendPackets();
        peers::Show('Y',wait,owner.mPool.Size(),owner.mLast);
    }
    static void Clear(Peer* p) {
        p->mSamples.Clear();
        Expect(!p->mSamples.BeginIndex() && !p->mSamples.EndIndex());
    }
    static void Window(Peer* p) {
        using namespace peers;
        auto& ring=p->mSamples;
        Show('D',p->mState,p->mReceiveCompression,p->mLastReceive,p->mRemoteTimestamp,
             U(p->mExpected),U(p->mRemoteExpected),p->mReceiveMask,p->mReceivedBytes,
             U(p->mInputClosed),U(bool(p->mDecoder)),p->mAckSequence+0u,p->mDeadline,p->mLatency,
             ring.BeginIndex(),ring.EndIndex(),ring.Size() ? ring.Jitter(p->mLatency) : 0.f);
        Data(p->mPeerNonce.data(),32);
        for (const auto& packet:p->mEarly) Show('E',U(packet->DataNumber()),U(packet->Sequence()));
        for (const auto& packet:p->mUnacked) Show('U',U(packet->DataNumber()),U(packet->Sequence()));
        gpg::MD5Digest value{};
        p->mReceiveDigest.Final(value.data());
        Show('R',value);
    }
    static void Error(CNetSteamConnector& owner,unsigned mode) {
        auto p=owner.Add(2,0x61+mode);
        p->mReceiveCompression=1;
        p->Establish();
        auto packet=owner.mPool.Allocate();
        auto n=mode ? 1u : 1100u;
        auto bytes=peers::Wire(4,1,0,std::string(n,char(0xff)));
        packet->size=unsigned(bytes.size());
        std::memcpy(packet->bytes.data(),bytes.data(),bytes.size());
        p->ProcessData(packet);
        if (mode==1) {
            packet=owner.mPool.Allocate();
            auto end=peers::Wire(4,2,1);
            packet->size=unsigned(end.size());
            std::memcpy(packet->bytes.data(),end.data(),end.size());
            p->ProcessData(packet);
        } else if (mode==2) {
            SteamPacket close;
            close.bytes[0]=SteamPacket::Disconnect;
            p->ProcessControl(close);
        } else if (mode==3) p->FlushInput();
        Expect(p->mState==5 && p->mInputClosed);
        peers::Show('X',mode,p->mState);
    }
    static void FillPool(CNetSteamConnector& owner) {
        for (unsigned i=0;i<24;++i) owner.mPool.Recycle(std::make_unique<SteamPacket>());
        peers::Show('F',owner.mPool.Size());
    }
    static void Stats(CNetSteamConnector& owner,int n) {
        for (int i=0;i<5;++i) owner.Record(i&1,peers::epoch+i*100,i*51);
        auto result=owner.GetStats(n);
        peers::Show('w',result.begin,result.end,unsigned(result.entries.size()));
        for (auto& e:result.entries) peers::Show('r',e.direction,e.time,e.bytes);
    }
};
} // namespace Moho

namespace peers {
using namespace Moho;
using Peer=CNetSteamConnection;
static struct Host final : SteamPeerHost {
    bool Endpoint(Q id,SteamEndpoint& out) override {
        out={address,port};
        return Query(id);
    }
    void Wake() override { ++wakes; }
    bool Submit(Q id,const char* bytes,U size) override { return Transmit(id,bytes,size); }
    bool Available(U& n) override { return HasPacket(n); }
    bool Read(Q& id,char* data,U cap,U& size) override { return ReceivePacket(id,data,cap,size); }
    void Notify(void* handle) override {
        Expect(handle==reinterpret_cast<void*>(event));
        ++notifications;
    }
    int64_t Ticks() const override { return int64_t(ticks); }
} host;
static struct Receiver final : IMessageReceiver {
    void Receive(CMessage& msg,CMessageDispatcher&) override { OnMessage(msg.Data(),msg.Size()); }
} receiver;
static struct LogHost final : NetPacketLogHost {
    const char* Temp() override { return LogTemp(); }
    int HostName(char* name,int n) override { return LogHostname(name,n); }
    void* Open(const char* p,const char* m) override { return LogOpen(p,m); }
    uint32_t Seconds() override { return 0x92345678; }
    void Write(void* h,const void* p,U size,U count) override { LogWrite(h,p,size,count); }
    void Close(void* h) override { LogClose(h); }
    void Log(const char* message) override { Line(message); }
} logHost;
struct DumpTarget final : gpg::LogTarget {
    void OnMessage(int category,const std::string& msg,const std::vector<std::string>&,int) override {
        Expect(category==1 && dumping);
        Line(msg);
    }
};
struct Connector final : CNetSteamConnector {
    explicit Connector(const SteamSettings& settings) : CNetSteamConnector(host,epoch,settings) {}
    void Release() override { std::abort(); }
};
static std::unique_ptr<Connector> owner;
static void Begin(U compression,int ack,int delay) {
    gpg::time::gFrequency=1000000;
    gpg::time::gSecondsPerTick=1.e-6f;
    SteamSettings settings;
    settings.packetLog=logging ? &logHost : nullptr;
    settings.ackDelay=ack;
    settings.sendDelay=delay;
    settings.compression=int(compression);
    owner=std::make_unique<Connector>(settings);
}
static void Basic() {
    U ip=address;
    uint16_t p=port;
    Expect(!owner->Connect(ip,p) && !owner->Pending(ip,p) && !owner->Accept(ip,p));
    owner->Reject(ip,p);
    owner->SetEvent(reinterpret_cast<void*>(event));
    Show('B',U(owner->Protocol()),U(owner->LocalPort()),ip,U(p),U(owner->Self().expired()));
}
static Peer* Incoming(Q id) { return SteamTrace::Incoming(*owner,id); }
static Peer* Connect(Q id,bool accept) {
    return accept ? static_cast<Peer*>(owner->Accept(id)) : owner->Connect(id);
}
static void Register(Peer* p) { p->Register(0,256,receiver); }
static void Reject(Q id) { owner->Reject(id); }
static void Pending() {
    Q result=0x123456789abcdef0ULL;
    bool pending=owner->Pending(result);
    Show('p',U(pending),result);
}
static void Inspect(Peer* p) { SteamTrace::Inspect(p); }
static void Endpoint(Peer* p) {
    auto ip=p->Address();
    auto prt=p->Port();
    Expect(p->AddressString().empty());
    Show('a',ip,U(prt),p->LastReceiveAge());
}
static void Timing(Peer* p,Q t,float l,int tries,uint16_t s,bool ack) {
    SteamTrace::Timing(p,t,l,tries,s,ack);
}
static void Send(Peer* p,U type,const std::string& data) {
    CMessage m{uint8_t(type)};
    m.Append(data.data(),unsigned(data.size()));
    owner->Send(m,p);
}
static void Dispatch() { owner->Dispatch(); }
static void Poll() { owner->Poll(); }
static void Close(Peer* p) { p->CloseSend(); }
static void Disconnect(Peer* p) { p->Disconnect(); }
static void Drain(Peer* p) { SteamTrace::Drain(p); }
static void Input(Peer* p,const char* data,U n,bool close) { SteamTrace::Input(p,data,n,close); }
static void Setup(Peer* p,const Control& c) { SteamTrace::Setup(p,c); }
static void Step(Peer* p) { SteamTrace::Step(p); }
static void FillPool() { SteamTrace::FillPool(*owner); }
static void Stats(int n) { SteamTrace::Stats(*owner,n); }
static void Error(U mode) { SteamTrace::Error(*owner,mode); }
static void Process() { SteamTrace::Receive(*owner); }
static void Service() { SteamTrace::Service(*owner); }
static void Window(Peer* p) { SteamTrace::Window(p); }
static void Clear(Peer* p) { SteamTrace::Clear(p); }
static void Dump() {
    dumping=true;
    DumpTarget target;
    gpg::GetLogBuffer()->AddTarget(&target);
    owner->Dump();
    gpg::GetLogBuffer()->RemoveTarget(&target);
    dumping=false;
}
static void End() { owner.reset(); }
} // namespace peers
#include "steampeer_script.inc"
int main(int argc,char** argv) { return peers::Run(argc,argv); }
