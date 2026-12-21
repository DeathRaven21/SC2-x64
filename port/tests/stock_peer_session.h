#pragma once
#include "stock_peer_pipes.h"
#include "../src/moho/SimCommand.h"
#include <array>

namespace localpeer {
// A pair of ordinary clients. Both managers index the same two sources in
// the same order. Only the one owned by this process accepts local input.
class Session final : private IClientEvents {
    unsigned seat;
    std::shared_ptr<CNetTCPConnector> transport;
    std::unique_ptr<IClientManager> manager;
    CNetClient* other=nullptr;
    std::array<unsigned,6> receipt{};
    unsigned disconnected=0;
    bool received=false,stopping=false;

    void Flush() {
        transport->FlushPending();
        transport->Dispatch();
    }

    template<class Condition> void Wait(Condition complete,const char* reason) {
        auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(180);
        for (unsigned polls=1;;++polls) {
            manager->Poll();
            Flush();
            Check(!disconnected || stopping,"peer left during simulation");
            if (complete()) return;
            if (std::chrono::steady_clock::now()>=deadline) {
                std::fprintf(stderr,"wait %s transport %s\n",reason,manager->WaitStatus().ToString().c_str());
                throw std::runtime_error(reason);
            }
            if (!(polls%64)) Sleep(1);
            else if (!SwitchToThread()) YieldProcessor();
        }
    }
    void OnPayload(IClient& client,const gpg::MemBuffer<const char>& bytes) override {
        Check(&client==other && !received && bytes.Size()==sizeof receipt,"unexpected receipt");
        std::memcpy(receipt.data(),bytes.mBegin,sizeof receipt);
        received=true;
    }
    void OnDisconnected(IClient& client) override {
        Check(&client==other && !disconnected,"wrong disconnection");
        ++disconnected;
    }
    void OnEjectRequest(IClient&,IClient&) override {
        throw std::runtime_error("unexpected ejection");
    }
    void OnGameSpeed(IClient&,int) override {}
    void OnWait(const ClientWait&) override {}
    void OnResume() override {}
public:
    Session(Pipes& pipes,IMessageReceiver& decoder):seat(pipes.seat) {
        auto owner=NET_MakeTCPConnector(pipes,uint16_t(Pipes::port+seat));
        Check(bool(owner),"connector creation");
        auto* connection=seat ? owner->Connect(Pipes::address,Pipes::port) :
                                owner->Accept(Pipes::address,Pipes::port+1);
        Check(connection!=nullptr,"peer connection");
        // The manager calls the connector's virtual Release on destruction.
        // Its weak_ptr borrows this token, which outlives the manager.
        transport={owner.get(),[](INetConnector*){}};
        manager=CreateClientManager(2,0,true,transport);
        owner.release();
        manager->SetEvents(this);
        for (unsigned i=0;i<2;++i) {
            auto name=i?"Player 2":"Player 1";
            if (i==seat) manager->AddLocal(name,i,i,i);
            else other=manager->AddNet(name,i,i,i,*connection);
        }
        manager->Register(0,31,decoder);
        // Let the TCP connector's listener handshake precede all game traffic.
        Wait([&] { return connection->GetState()==CNetTCPConnection::State::Connected; },
             "connection handshake");
        manager->Ready();
        Wait([&] { return manager->EveryoneReady(); },"ready exchange");
        Check(manager->LocalClient()->mCommandSource==seat &&
              other->mCommandSource==1-seat,"command source assignment");
    }
    Session(const Session&)=delete;
    IClientManager& Clients() { return *manager; }
    void Dispatch(unsigned beat) {
        Wait([&] { return manager->AvailableBeat()>=beat; },"beat acknowledgements");
        Check(other->QueuedBeat()>=beat && manager->LocalClient()->QueuedBeat()>=beat,
              "dispatch before both queues");
        manager->DispatchBeat(beat);
        Flush();
    }
    void Stop(unsigned beat,unsigned orders,const SimChecksum& digest) {
        std::array<unsigned,6> local{beat,orders,digest[0],digest[1],digest[2],digest[3]};
        stopping=true;
        other->SendPayload(local.data(),unsigned(sizeof local));
        Flush();
        Wait([&] { return received || disconnected; },"final peer state");
        Check(received && receipt==local && other->LatestBeatDispatchedRemote()==beat &&
              other->AvailableBeatRemote()==beat,"remote final state mismatch");
        if (auto* peer=other->Connection()) {
            peer->CloseSend();
            Flush();
        }
        Wait([&] { return disconnected==1; },"peer half-close");
        Check(!other->Connection() && !other->Active(),"peer disconnect");
    }
};
} // namespace localpeer
