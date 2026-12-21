#include "../src/moho/NetTCP.h"
namespace tcpfixture {
using Moho::NetSocket;
using Moho::InvalidSocket;
using TCPHost=Moho::NetTCPHost;
}
#include "tcp_fixture.h"
#include "nettcp_script.inc"

namespace tcpfixture {
struct Stream {
    Moho::INetTCPSocket& socket;
    uint16_t LocalPort() { return socket.LocalPort(); }
    uint32_t PeerAddress() { return socket.PeerAddress(); }
    uint16_t PeerPort() { return socket.PeerPort(); }
    bool AtEnd() { return socket.AtEnd(); }
    unsigned VirtRead(char* p,unsigned n) { return socket.VirtRead(p,n); }
    unsigned VirtReadNonBlocking(char* p,unsigned n) { return socket.VirtReadNonBlocking(p,n); }
    bool VirtWrite(const char* p,unsigned n) { return socket.VirtWrite(p,n); }
    bool VirtFlush() { return socket.VirtFlush(); }
    void VirtClose(unsigned m) { socket.VirtClose(gpg::Stream::Mode(m)); }
};
struct Session {
    StreamHost& host;
    uint16_t port;
    uint32_t ip;
    std::unique_ptr<Moho::INetTCPServer> server;

    Session(StreamHost& h,uint16_t p,uint32_t a) : host(h),port(p),ip(a) { Retry(); }
    void Retry() {
        if (!server) server=Moho::NET_CreateTCPServer(host,port,ip);
        if (!server) return;
        auto local=server->LocalPort();
        std::printf("server%u ",local);
        if (auto socket=server->Accept()) {
            Stream s{*socket};
            Exercise(s,host.serial);
        }
    }
    void Connect() {
        auto client=Moho::NET_TCPConnect(host,host.ip,host.remote);
        if (client) {
            if (client->PeerAddress()!=host.ip || client->PeerPort()!=host.remote) std::abort();
            client->VirtWrite("request",7);
        }
    }
    void Close() { if (server) { server->Close(); server->Close(); } }
};
} // namespace tcpfixture

int main(int argc,char** argv) {
    struct Finished final : gpg::Stream {
        bool VirtAtEnd() override { return true; }
    } finished;
    char byte=0;
    finished.mReadPos=&byte;
    finished.mReadEnd=&byte+1;
    if (finished.AtEnd()) return 5;
    ++finished.mReadPos;
    if (!finished.AtEnd()) return 6;
    return tcpfixture::Run<tcpfixture::Session>(argc>1 ? std::atoi(argv[1]) : 128);
}
