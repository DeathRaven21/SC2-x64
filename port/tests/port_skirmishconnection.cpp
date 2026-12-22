#include "skirmishconnection_fixture.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/GSMConnection.h"
#include "../src/moho/GSMConnectionAdapter.h"
#include "../src/moho/Message.h"
#include "../src/moho/MauiEvent.h"

namespace skirmishconnection {
using namespace Moho;
struct Peer final:INetConnection {
    U id=0;
    U Address() const override { return 0; }
    unsigned short Port() const override { return 0; }
    float Latency() const override { return Ping(id); }
    float LastReceiveAge() const override { return 0; }
    void Send(const CMessage& message) override { Sent(id,message.Data(),message.Size()); }
    void CloseSend() override {}
    std::string AddressString() const override { return {}; }
    void Disconnect() override {}
    std::uint64_t SteamId() const override { return 0; }
};
struct Native {
    Peer peers[8];
    std::shared_ptr<GSMConnection> connection=std::make_shared<GSMConnection>();
    SkirmishMenuHost host;
    SkirmishMenu menu{host};
    ui::Element source;
    explicit Native(Trial t) {
        Check(!host.ping && !host.testPing);
        host.SetConnection(connection);
        for (U j=0;j<t.Count();++j) {
            peers[j].id=t.Start()+j;
            connection->SetPeer(peers[j].id,&peers[j]);
        }
        connection->Adapter().BeginNetworkTest(9.5f,65);
    }
    ~Native() {
        std::weak_ptr<GSMConnection> weak=connection;
        connection.reset();
        Check(weak.expired() && host.ping(1)==0.f);
        host.testPing();
        host.SetConnection({});
        Check(!host.ping && !host.testPing);
    }
    U Latency(U id) { return Bits(host.ping(id)); }
    void Press(U key) {
        MauiEvent event;
        event.keyCode=int(key);
        Check(menu.Dispatch(SkirmishAction::TestPing,source,event,"ping"));
        auto value=connection->Adapter().TestSettings();
        Result(Bits(value.duration),value.messagesPerSecond);
    }
};
} // namespace skirmishconnection
int main(int argc,char** argv) {
    return skirmishconnection::Run<skirmishconnection::Native>(argc,argv);
}
