#include "../src/moho/NetTCPConnector.h"
#include "gpg/Time.h"
namespace tcpfixture {
using Moho::NetSocket;
using Moho::InvalidSocket;
using TCPHost=Moho::NetTCPConnectorHost;
}
#include "tcpconnector_fixture.h"

namespace tcpfixture {
using namespace Moho;
struct Conn {
    CNetTCPConnection* instance=nullptr;
    explicit operator bool() const { return instance; }
    void Info() const {
        Report(Id(instance->Socket()),unsigned(instance->GetState()),instance->Address(),
               instance->Port(),instance->AddressString().c_str(),instance->Latency(),
               instance->LastReceiveAge(),instance->SteamId());
    }
    void Send(const std::string& raw) {
        CMessage message(uint8_t(raw[0]),unsigned(raw.size()-3));
        std::memcpy(message.Payload(),raw.data()+3,raw.size()-3);
        instance->Send(message);
    }
    void CloseSend() { instance->CloseSend(); }
    void Disconnect() { instance->Disconnect(); }
};

struct Session final : IMessageReceiver,Observer {
    CNetTCPConnector* instance;
    Session(Host& h,uint16_t port,bool wake=false) {
        if (wake) {
            h.local=port;
            instance=new CNetTCPConnector(h,Handle(h.next++),reinterpret_cast<void*>(0x173));
        } else instance=NET_MakeTCPConnector(h,port).release();
    }
    ~Session() { Drop(); }
    void Drop() {
        auto* p=instance;
        instance=nullptr;
        if (p) p->Release();
    }
    void Basics() {
        if (instance->Protocol()!=NETPROTO_TCP || !instance->Self().expired()) std::abort();
        auto stats=instance->GetStats(100);
        if (stats.begin || stats.end || !stats.entries.empty()) std::abort();
        uint64_t id=1234;
        if (instance->Connect(id) || instance->Pending(id) || id!=1234 || instance->Accept(id))
            std::abort();
        instance->Reject(id);
        instance->Send(CMessage(66),nullptr);
        instance->Dump();
        std::printf("port%u ",instance->LocalPort());
    }
    Conn Connect(Word a,uint16_t p) { return {instance->Connect(a,p)}; }
    Conn Accept(Word a,uint16_t p) { return {instance->Accept(a,p)}; }
    void Reject(Word a,uint16_t p) { instance->Reject(a,p); }
    bool Pending(Word& a,uint16_t& p) { return instance->Pending(a,p); }
    void Poll() { instance->Poll(); }
    void Dispatch() { instance->Dispatch(); }
    void SetEvent(unsigned ev) { instance->SetEvent(reinterpret_cast<void*>(uintptr_t(ev))); }
    void Arm(Conn c) { c.instance->Register(1,200,*this); }
    void Receive(CMessage& m,CMessageDispatcher& dispatcher) override {
        switch (Note(m.Data(),m.Size())) {
        case 1: static_cast<INetConnection&>(dispatcher).Disconnect(); break;
        case 2: Drop(); break;
        }
    }
    void DropPartial(Host& h) {
        h.channel[2].quietClose=true;
        Drop();
        if (!h.channel[2].closed) std::abort();
    }
};
} // namespace tcpfixture

#include "tcpconnector_script.inc"
int main(int argc,char** argv) {
    gpg::time::gFrequency=1048576;
    gpg::time::gSecondsPerTick=1.f/1048576;
    tcpfixture::Run(argc>1 ? std::atoi(argv[1]) : 256);
}
