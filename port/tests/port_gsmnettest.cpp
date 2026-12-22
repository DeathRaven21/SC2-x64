#include "GSMConnectionAdapter.h"
#include "GSMConnection.h"
#include "gsmnettest_fixture.h"

namespace gsmnettest {
using namespace Moho;
void Show(const GSMConnectionAdapter& adapter) {
    auto settings=adapter.TestSettings();
    U bits;
    std::memcpy(&bits,&settings.duration,sizeof bits);
    std::printf("%x.%u",bits,settings.messagesPerSecond);
}
struct Peer final : INetConnection {
    U id=0;
    GSMConnectionAdapter* adapter=nullptr;
    U Address() const override { return 0; }
    unsigned short Port() const override { return 0; }
    float Latency() const override { return 0; }
    float LastReceiveAge() const override { return 0; }
    void Send(const CMessage& message) override {
        std::printf(" to%u.",id);
        Show(*adapter);
        gsmreceive::Sent(message.Data(),message.Size());
    }
    void CloseSend() override {}
    std::string AddressString() const override { return {}; }
    void Disconnect() override {}
    std::uint64_t SteamId() const override { return 0; }
};
struct Native {
    Peer peers[64];
    GSMConnection link;
    GSMConnectionAdapter& adapter=link.Adapter();
    explicit Native(Trial t) {
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        for (U n=0;n<t.Count();++n) {
            U id=t.Id(n);
            peers[n].id=id;
            peers[n].adapter=&adapter;
            U kind=(n+t.i/12)%3;
            if (kind!=1) link.SetPeer(id,&peers[n]);
            if (kind) lobby->recipients[id]=[this,n,kind](const CMessage& msg) {
                Check(kind==1);
                peers[n].Send(msg);
            };
        }
        link.SetLobby(lobby);
    }
    void Broadcast() {
        adapter.BeginNetworkTest(9.5f,65);
        adapter.BroadcastNetworkTest();
        std::printf(" test");
        Show(adapter);
    }
};
} // namespace gsmnettest
int main(int argc,char** argv) { return gsmnettest::Run<gsmnettest::Native>(argc,argv); }
