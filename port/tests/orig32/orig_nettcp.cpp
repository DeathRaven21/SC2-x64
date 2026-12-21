#include "net_tcp.h"
namespace tcpfixture {
using namespace tcp32;
}
#include "../tcp_fixture.h"
#include "../nettcp_script.inc"

namespace tcpfixture {
static U Slot(U object,unsigned i) { return (*reinterpret_cast<U**>(object))[i]; }
struct Stream {
    U socket;
    uint16_t LocalPort() { return uint16_t(Call(Slot(socket,10),{0,socket})); }
    uint32_t PeerAddress() { return Call(Slot(socket,11),{0,socket}); }
    uint16_t PeerPort() { return uint16_t(Call(Slot(socket,12),{0,socket})); }
    bool AtEnd() { return Call(0x4b06e0,{0,socket})!=0; }
    unsigned VirtRead(char* p,unsigned n) { return Call(Slot(socket,3),{0,socket},{P(p),n}); }
    unsigned VirtReadNonBlocking(char* p,unsigned n) { return Call(Slot(socket,4),{0,socket},{P(p),n}); }
    bool VirtWrite(const char* p,unsigned n) { return Call(Slot(socket,7),{0,socket},{P(p),n})&255; }
    bool VirtFlush() { return Call(Slot(socket,8),{0,socket})&255; }
    void VirtClose(unsigned m) { Call(Slot(socket,9),{0,socket},{m}); }
    ~Stream() { Call(Slot(socket,0),{0,socket},{1}); }
};
struct Session {
    StreamHost& host;
    uint16_t port;
    U ip,server=0;
    Session(StreamHost& h,uint16_t p,U a) : host(h),port(p),ip(a) {
        RedirectTCP(host);
        Retry();
    }
    ~Session() { if (server) Call(Slot(server,0),{0,server},{1}); }
    void Retry() {
        if (!server) server=Call(0x4b0ff0,{0,0,0,0,0,port},{ip});
        if (!server) return;
        auto local=uint16_t(Call(Slot(server,1),{0,server}));
        std::printf("server%u ",local);
        if (auto socket=Call(Slot(server,2),{0,server})) {
            Stream s{socket};
            Exercise(s,host.serial);
        }
    }
    void Connect() {
        auto socket=Call(0x4b0cf0,{0,host.ip},{host.remote});
        if (socket) {
            Stream s{socket};
            if (s.PeerAddress()!=host.ip || s.PeerPort()!=host.remote) std::abort();
            s.VirtWrite("request",7);
        }
    }
    void Close() {
        if (!server) return;
        Call(Slot(server,3),{0,server});
        Call(Slot(server,3),{0,server});
    }
};
} // namespace tcpfixture

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace tcpfixture;
    U base[7]{};
    for (U dtor:{0x4b0760u,0x4b0810u}) Call(dtor,{0,P(base)},{0});
    Call(0x4b0800,{P(base)});
    if (base[0]!=0x13a6bc8) return 3;
    Call(0x4b0e70,{P(base),InvalidSocket});
    if (base[0]!=0x1344400 || base[1]!=InvalidSocket) return 7;
    Call(0x4b0e80,{0,P(base)},{0});
    U buf[0x1028/4]{};
    if (Call(0x4b0780,{P(buf),InvalidSocket})!=P(buf) ||
        buf[0]!=0x13443c8 || buf[8]!=3) return 4;
    buf[9]=1;
    ++buf[3];
    if (Call(0x4b06e0,{0,P(buf)})) return 5;
    ++buf[2];
    if (!Call(0x4b06e0,{0,P(buf)})) return 6;
    Call(0x4b0830,{},{P(buf)});
    return Run<Session>(argc>1 ? std::atoi(argv[1]) : 128);
}
