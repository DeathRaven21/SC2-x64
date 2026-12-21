#include "client_native.h"
#include "clientnet_fixture.h"

namespace clients {
struct Wire final : INetConnection {
    float age=5;
    U disconnected=0;
    ~Wire() {
        for (U j=0;j<256;++j) Check(!Receiver(std::uint8_t(j)));
    }
    U Address() const override { return 0; }
    std::uint16_t Port() const override { return 0; }
    float Latency() const override { return 1.125f; }
    float LastReceiveAge() const override { return age; }
    void Send(const CMessage& msg) override { Check(!disconnected); Packet(msg.Data(),msg.Size()); }
    void CloseSend() override { Check(false); }
    std::string AddressString() const override { return {}; }
    void Disconnect() override { Check(!disconnected++); }
    std::uint64_t SteamId() const override { return 0; }
};
struct Wires { Wire endpoints[2]; };

struct NetDriver : Wires,Host,IClientEvents {
    NetDriver() : Host(3,-1,true) {
        mLastDisconnectedId=0;
        SetEvents(this);
    }
    void OnDisconnected(IClient& c) override { std::printf(" left%u",c.mIndex); }
    void OnEjectRequest(IClient&,IClient&) override { Check(false); }
    void OnGameSpeed(IClient&,int) override { Check(false); }
    void OnWait(const ClientWait&) override { Check(false); }
    void OnResume() override { Check(false); }
    void Install() {
        AddLocal("local",0,71,1);
        for (U i=1;i<=2;++i) {
            Wire& connection=endpoints[i-1];
            auto* c=AddNet(Nickname(i).c_str(),i,71+i,i+10,connection);
            Check(C(i)==c && c->mId==71+i && c->mCommandSource==i+10);
            for (U j=0;j<256;++j)
                Check(connection.Receiver(std::uint8_t(j))==((j<60 || (j>=110 && j<120)) ? c : nullptr));
        }
    }
    void Age(U i,float ms) { endpoints[i-1].age=ms; }
    void In(U i,U type,const std::string& data) {
        CMessage msg(std::uint8_t(type),unsigned(data.size()));
        std::memcpy(msg.Payload(),data.data(),data.size());
        std::printf(" got%u",endpoints[i-1].Dispatch(msg));
    }
    void Out(U i,U type,const std::string& data) {
        CMessage msg(std::uint8_t(type),unsigned(data.size()));
        std::memcpy(msg.Payload(),data.data(),data.size());
        C(i)->Send(msg);
    }
    void Test() { std::printf(" check%u",CheckTimeouts()); }
    void AddRequests(U first) {
        for (U i=0;i<3;++i) C(2)->RequestEject(*C((first+i)%3),i+17);
    }
    void Trace() {
        std::printf(" last%u",mLastDisconnectedId);
        for (U i=1;i<=2;++i) {
            auto* c=C(i);
            auto& w=endpoints[i-1];
            Check(c->Connection()==(w.disconnected ? nullptr : &w));
            std::printf(" c%u:%u,%u,%u,%u,%u,%u,%u,%.3f,%.6f",i,w.disconnected,c->mReady,c->mEjectPending,
                c->mQueuedBeat,unsigned(c->mSpeedLimit),c->mLatestAckReceived[i],unsigned(c->mEjectRequests.size()),
                c->Latency(),c->LastReceiveAge());
        }
    }
    void History() {
        auto stats=GetStats(125);
        for (auto& e:stats.entries) Hist(e.direction,e.time,e.bytes);
    }
};
} // namespace clients
int main(int argc,char** argv) {
    clients::Capture capture;
    return clients::Network<clients::NetDriver>(argc>1?std::atoi(argv[1]):256);
}
