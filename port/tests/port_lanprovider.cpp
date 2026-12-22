#include "lanprovider_native.h"
#include "MessageWait.h"
#include <chrono>
#include <future>

// Exercise the native worker ownership once, with synthetic datagrams and
// synthetic event handles. The service does not use sockets or a live clock
// to decide when the worker iterations end.
namespace lanprovider {
namespace {
int first,second;
HANDLE WINAPI CreateWait(LPSECURITY_ATTRIBUTES,BOOL,BOOL,LPCWSTR) { return &first; }
BOOL WINAPI CloseWait(HANDLE value) { Check(value==&first);return TRUE; }
BOOL WINAPI SignalWait(HANDLE value) { Check(value==&first);return TRUE; }
DWORD WINAPI WaitCall(DWORD,const HANDLE*,DWORD,DWORD,DWORD) { Check(false);return 0; }

struct Transport final : NetDatagramHost {
    U outbound=0,received=0,closed=0,destroyed=0;
    bool finding=true;
    int Startup(std::uint16_t version) override { Check(version==0x101);return 0; }
    int LastError() override { return 10035; }
    void Log(const char*) override { Check(false); }
    NetSocket Socket(int family,int type,int protocol) override {
        Check(family==2 && type==2 && protocol==17);
        return NetSocket(0x100000001ULL);
    }
    int Bind(NetSocket s,U address,unsigned short port) override {
        Check(s==0x100000001ULL && address==0 && port==(finding?0:15001));
        return 0;
    }
    int Nonblocking(NetSocket,bool on) override { Check(on);return 0; }
    int Close(NetSocket s) override { Check(s==0x100000001ULL);++closed;return 0; }
    int EventSelect(NetSocket,void* event,int flags) override { Check(event==&second && flags==1);return 0; }
    int Broadcast(NetSocket,bool on) override { Check(on);return 0; }
    int SendTo(NetSocket,const char* bytes,int count,U address,unsigned short port) override {
        if (finding) Check(count==3 && int((unsigned char)bytes[0])==0xf5 && address==~0u && port==15001);
        else Check(count>8 && int((unsigned char)bytes[0])==0xf6 && address==123 && port==9001);
        ++outbound;
        return count;
    }
    int ReceiveFrom(NetSocket,char* bytes,int capacity,U& address,unsigned short& port) override {
        if (finding || received) return -1;
        Check(capacity>=3);
        ++received;
        address=123;
        port=9001;
        bytes[0]=char(0xf5);
        bytes[1]=3;
        bytes[2]=0;
        return 3;
    }
    void* CreateSocketEvent() override { return &second; }
    bool ResetSocketEvent(void* event) override { Check(event==&second);return true; }
    bool CloseSocketEvent(void* event) override { Check(event==&second);++destroyed;return true; }
};

void Threaded() {
    Transport host;
    MessageWaitSet events({CreateWait,CloseWait,SignalWait,WaitCall});
    std::promise<unsigned> ready;
    auto services=LanConnObject::Transport(host,events);
    services.readGame=[](GSMGameData& game) { game.mUnknown44=9876;return true; };
    services.wait=[&](unsigned ms) { ready.set_value(ms);return false; };
    GSMLobby::Factories factories;
    factories.lan=[&] { return std::make_unique<LanConnObject>(services); };
    GSMLobby lobby(std::move(factories));
    auto* lan=static_cast<LanConnObject*>(lobby.StartLAN());
    GSMConnection::Lobby slots;
    lobby.Bind(slots);
    auto finish=[&](unsigned ms) {
        auto result=ready.get_future();
        Check(result.wait_for(std::chrono::seconds(10))==std::future_status::ready);
        Check(result.get()==ms);
    };
    Check(lan && lan->StartFind(&host,{},2));
    finish(1000);
    lan->StopFind();
    Check(host.closed==1 && host.destroyed==1 && host.outbound==1);
    host.finding=false;
    ready={};
    GSMGameData game;
    game.mUnknown44=9876;
    slots.beginLAN(game,2);
    finish(100);
    slots.closeLAN();
    Check(host.closed==2 && host.destroyed==2 && host.outbound==2 && host.received==1);
    lobby.ReleaseLAN();
    slots.beginLAN(game,2);
    slots.closeLAN();
    Check(!lobby.LAN());
}
} // namespace
} // namespace lanprovider

int main(int argc,char** argv) {
    lanprovider::Threaded();
    return lanprovider::Run<lanprovider::Native>(argc,argv);
}
