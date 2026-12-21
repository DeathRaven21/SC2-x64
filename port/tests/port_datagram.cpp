#include "../src/moho/NetDatagram.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

namespace {
using namespace Moho;
using Transport=NetDatagramHost;

#include "datagram_script.inc"

struct Handler final : INetDatagramHandler {
    explicit Handler(Fixture& f) : fixture(f) {}
    Fixture& fixture;
    INetDatagramSocket* owner=nullptr;
    void OnDatagram(const NetDatagram& packet,INetDatagramSocket& socket,uint32_t address,
                    uint16_t port) override {
        if (&socket!=owner) std::abort();
        fixture.OnReceive(packet.begin(),unsigned(packet.size()),unsigned(packet.capacity()),address,port);
    }
};

void Fixture::Run(uint16_t port,const char* data,unsigned n) {
    Handler handler(*this);
    auto socket=NET_OpenDatagramSocket(*this,port,handler);
    if (!socket) return;
    handler.owner=socket.get();
    NetDatagram packet;
    packet.resize(n,0);
    std::memcpy(packet.begin(),data,n);
    socket->Send(packet,port);
    socket->Send(packet,0x01020304,port);
    packet.ResetStorage();
    if (packet.size() || packet.capacity()!=64 || packet.begin()!=packet.mInline) std::abort();
    if (step!=8) {
        std::printf("event=%d ",socket->GetEvent()!=nullptr);
        std::printf("event=%d ",socket->GetEvent()!=nullptr);
    }
    socket->Pull();
    socket->Pull();
}

void Guard() {
    struct Quiet final : Fixture {
        bool failBind=false;
        int Startup(uint16_t) override { return 0; }
        NetSocket Socket(int,int,int) override { return Key(); }
        int Bind(NetSocket,uint32_t,uint16_t) override {
            if (failBind) throw std::runtime_error("injected bind failure");
            return 0;
        }
        int Broadcast(NetSocket,bool) override { return 0; }
        int Nonblocking(NetSocket,bool) override { return 0; }
        int Close(NetSocket) override { ++closed; return 0; }
        int ReceiveFrom(NetSocket,char*,int n,uint32_t&,uint16_t&) override { return n+1; }
    } host;
    Handler handler(host);
    try {
        auto socket=NET_OpenDatagramSocket(host,0,handler);
        socket->Pull();
        std::abort();
    } catch (const std::length_error&) {}
    host.failBind=true;
    try {
        NET_OpenDatagramSocket(host,0,handler);
        std::abort();
    } catch (const std::runtime_error&) {}
    if (host.closed!=2) std::abort();
}
}

int main(int argc,char** argv) {
    Guard();
    RunTests(argc>1?std::atoi(argv[1]):512);
}
