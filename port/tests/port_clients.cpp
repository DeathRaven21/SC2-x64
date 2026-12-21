#include "client_native.h"
namespace clients {
struct Sender : CClientBase {
    using CClientBase::CClientBase;
    float Latency() const override { return 0; }
    float LastReceiveAge() const override { return 0; }
    void Send(const CMessage& message) override { Packet(message.Data(),message.Size()); }
    INetConnection* Connection() const override { return nullptr; }
    void Dump() const override {}
};
struct Driver : Host,IClientEvents {
    Driver(U n,int speed,bool changes) : Host(n,speed,changes) { SetEvents(this); }
    void Broadcast(const CMessage& message) override {
        Packet(message.Data(),message.Size());
        CClientManagerImpl::Broadcast(message);
    }
    void OnEjectRequest(IClient& target,IClient& from) override {
        std::printf(" req%u,%u",target.mIndex,from.mIndex);
    }
    void OnGameSpeed(IClient& c,int speed) override { std::printf(" speed%u,%d",c.mIndex,speed); }
    void OnWait(const ClientWait&) override { Check(false); }
    void OnResume() override { Check(false); }
    U Bits(U x) { return CountAckBits(x); }
    void Add(const std::string& name,U i,U id,U source) {
        auto c=AddNull(name.c_str(),i,id,source);
        Check(c==C(i) && c->mIndex==i && c->mId==id && c->mNickname==name);
        Check(c->mCommandSource==source && c->ValidCommandSources().GetNext(~0u)==source);
        Check(c->mLatestAckReceived.size()==ClientCount());
        Check(!c->Latency() && !c->LastReceiveAge() && !c->Connection());
    }
    void Initial(U count) {
        Check(!C(count) && !C(~0u) && !LocalClient() && Connector().expired());
        for (U i=0;i<count;++i) Check(FindClient(100+i%5)==C(i%5));
        Check(!FindClient(99) && mAckBeats.size()==count);
        for (auto beat:mAckBeats) Check(!beat);
        Trace(0);
    }
    void Request(U i,U from,U b) { RequestEject(*C(from),i,b); }
    void Remove(U i,U from) { C(i)->RemoveRequester(*C(from)); }
    void Eject(U i) { C(i)->Eject(); }
    void Trace(U i) {
        auto c=C(i);
        std::printf(" %u:%u%u%u %d %u/%u/%u/%u %u",i,c->Active(),c->mReady,c->mEjected,
                    c->SpeedLimit(),c->QueuedBeat(),c->LatestBeatDispatchedRemote(),
                    c->AvailableBeatRemote(),c->EjectBeat(),c->LatestAckReceived().at(i));
        gpg::fastvector_n<IClient*,2> list;
        for (int pass=0;pass<2;++pass) c->EjectRequesters(list);
        for (auto* p:list) std::printf(",%u",p->mIndex);
    }
    void Clients(U count,bool dump) {
        for (U i=0;i<count;++i) Trace(i);
        if (dump) C(0)->Dump();
    }
    void Gates(U b) {
        std::printf(" %u:%u%u%u %d",b,AnyQueued(b),AllQueued(b),AllAcknowledged(b),EffectiveGameSpeed());
        for (auto& c:mClients) std::printf("%u%u",c->HasQueued(b),c->HasAcks(b));
    }
    void Messages(U k) {
        Sender sender(*this,"sender",0,0,BVIntSet{},0);
        std::string text(k%123,char(k));
        sender.SendPayload(text.data(),unsigned(text.size()));
        RequestGameSpeed(-2);
        SetSpeedLimit(-4);
        for (U i=ClientCount();i--;) ApplyGameSpeed(*C(i),2,i+5);
        ApplyGameSpeed(*C(0),1,4);
        std::printf(" %d %u",GameSpeed(),PartiallyQueuedBeat());
    }
    void Stats() {
        int marker;
        SetEvent(&marker);
        Check(mEvent==&marker);
        SetEvent(nullptr);
        ticks+=2048;
        Check(Timestamp()==2098765 && Timestamp()==2098766);
        Record(1,123);
        auto stats=GetStats(500);
        Check(stats.entries.size()==1 && stats.entries[0].direction==1 && stats.entries[0].bytes==123);
        Check(stats.begin==1500000 && stats.end==2000000);
    }
};
} // namespace clients

int main(int argc,char** argv) {
    clients::Capture logs;
    auto empty=Moho::CreateClientManager(0,0,false);
    clients::Check(!empty->ClientCount());
    return clients::Run<clients::Driver>(argc>1 ? std::atoi(argv[1]) : 512);
}
