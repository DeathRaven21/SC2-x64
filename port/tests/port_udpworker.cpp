#include "../src/moho/NetUDPWorker.h"
#include "gpg/Time.h"
#include "udp_log_native.h"
#include "udpworker_fixture.h"
#include <stdexcept>

namespace udp {
namespace worker {
using namespace Moho;
static NetUDPWorkerHost::Work service;
static std::weak_ptr<INetConnector> weak;
static CNetUDPConnector* connector;
static bool eventClosed=false,failLaunch=false,failRegistration=false;
static std::weak_ptr<INetNATTraversalHandler> handler;
struct Provider final : INetNATTraversalProvider {
    void Register(uint16_t port,const std::weak_ptr<INetNATTraversalHandler>& h) override {
        if (failRegistration) throw std::runtime_error("synthetic registration failure");
        auto target=h.lock();
        Registration(port,bool(target));
        handler=h;
        if (target) target->Queue(remoteAddress,remotePort,"\x08xyz",4);
    }
    void OnDatagram(uint16_t local,U ip,uint16_t port,const char* data,unsigned count) override {
        Show('n',U(local),ip,U(port));
        Bytes(data,count);
    }
};
static std::shared_ptr<Provider> provider;

struct Host : NetUDPWorkerHost {
    int Startup(uint16_t version) override { return worker::Startup(version); }
    int LastError() override { return worker::LastError(); }
    void Log(const char* text) override { Logging(text); }
    NetSocket Socket(int family,int type,int protocol) override {
        return worker::Socket(family,type,protocol)?socketKey:InvalidSocket;
    }
    int Nonblocking(NetSocket s,bool on) override { return worker::Nonblocking(s,on); }
    int Bind(NetSocket s,U ip,uint16_t port) override { return worker::Bind(s,ip,port); }
    int Close(NetSocket s) override { return CloseSocket(s); }
    int EventSelect(NetSocket s,void* h,int flags) override { return Select(s,h,flags); }
    int Broadcast(NetSocket,bool) override { std::abort(); }
    void* CreateSocketEvent() override { return reinterpret_cast<void*>(CreateEvent()); }
    bool CloseSocketEvent(void* event) override {
        UDP_CHECK(uintptr_t(event)==wakeEvent && !eventClosed && sockets==1);
        eventClosed=true;
        return true;
    }
    bool ResetSocketEvent(void* event) override {
        UDP_CHECK(uintptr_t(event)==wakeEvent);
        ++resets;
        return true;
    }
    int SendTo(NetSocket s,const char* data,int count,U ip,uint16_t port) override {
        return worker::SendTo(U(s),data,count,ip,port);
    }
    int ReceiveFrom(NetSocket s,char* data,int capacity,U& ip,uint16_t& port) override {
        return ReadInbound(U(s),data,capacity,ip,port);
    }
    int SocketName(NetSocket s,U& ip,uint16_t& port) override {
        UDP_CHECK(s==socketKey);
        ip=0;
        port=localPort;
        return 0;
    }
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
    int64_t Ticks() const override { return int64_t(ticks); }
    int64_t FileTime() override { return int64_t(epoch*10+7); }
    void Launch(Work fn) override {
        if (failLaunch) throw std::runtime_error("synthetic launch failure");
        UDP_CHECK(!service);
        service=std::move(fn);
    }
    void SetupWorker(const char* name,int level) override { Priority(name,level); }
    void Wait(void* h,unsigned delay,bool alertable) override {
        UDP_CHECK(uintptr_t(h)==wakeEvent && alertable);
        OnWait(delay);
    }
    bool PacketLogEnabled() const override { return logEnabled; }
};

bool Create() {
    gpg::time::gFrequency=1000000;
    gpg::time::gSecondsPerTick=1.e-6f;
    eventClosed=false;
    if (ProviderPresent()) provider=std::make_shared<Provider>();
    UDPSettings settings;
    settings.compression=int(test&1);
    settings.packetLog=&logHost;
    settings.debug=int((test>>4)%4);
    connector=CNetUDPConnector::Create(std::make_shared<Host>(),bindPort,provider,settings);
    if (!connector) {
        UDP_CHECK(!service && !eventClosed);
        provider.reset();
        return false;
    }
    weak=connector->Self();
    UDP_CHECK(service && weak.lock().get()==connector && connector->Protocol()==NETPROTO_UDP);
    if (ProviderDies()) provider.reset();
    connector->SetEvent(reinterpret_cast<void*>(appEvent));
    return true;
}
void SetLogging() {}
void Contact(U ip,uint16_t port) { UDP_CHECK(connector->Connect(ip,port)); }
void ServiceApp() { connector->Poll(); }
void Stop() { connector->Release(); }
void RunWorker() { service(); }
void Dispose() {
    UDP_CHECK(!weak.expired() && !eventClosed);
    service={};
    UDP_CHECK(weak.expired() && handler.expired() && eventClosed);
    weak.reset();
    handler.reset();
    provider.reset();
}

// Additional native checks. There is no cross-ABI exception unwinder
// between the native runtime and the mapped 32-bit compiler runtime.
struct CleanupHost final : Host {
    int Startup(uint16_t) override { return 0; }
    NetSocket Socket(int,int,int) override { return socketKey; }
    int Nonblocking(NetSocket,bool) override { return 0; }
    int Bind(NetSocket,U,uint16_t) override { return 0; }
    int Close(NetSocket) override { ++sockets; return 0; }
    int EventSelect(NetSocket,void*,int) override { return 0; }
    void* CreateSocketEvent() override { return reinterpret_cast<void*>(wakeEvent); }
    void SetupWorker(const char*,int) override {}
    void Wait(void*,unsigned,bool) override { std::abort(); }
};
void Cleanup() {
    for (int mode:{0,1}) {
        sockets=0;
        eventClosed=false;
        failLaunch=mode==0;
        failRegistration=mode==1;
        auto host=std::make_shared<CleanupHost>();
        auto nat=std::make_shared<Provider>();
        std::weak_ptr<CleanupHost> life=host;
        try {
            CNetUDPConnector::Create(std::move(host),5432,nat);
            std::abort();
        } catch (const std::runtime_error&) {}
        UDP_CHECK(bool(service)==failRegistration);
        if (service) {
            UDP_CHECK(!life.expired());
            service();
            service={};
        }
        UDP_CHECK(life.expired() && sockets==1 && eventClosed);
    }
}

} // namespace worker
} // namespace udp

#include "udpworker_script.inc"
int main(int argc,char** argv) {
    udp::worker::Run(argc>1?unsigned(std::atoi(argv[1])):256);
    udp::worker::Cleanup();
}
