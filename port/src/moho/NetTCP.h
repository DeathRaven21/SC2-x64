#pragma once
#include "NetAddress.h"
#include "gpg/Stream.h"
#include <array>
#include <memory>

namespace Moho {

// The socket host owns the runtime and must outlive its streams and
// connectors. Address and port arguments follow NetSocketHost's convention.
struct NetTCPHost : NetSocketHost {
    virtual int SocketName(NetSocket,uint32_t& address,uint16_t& port)=0;
    virtual int PeerName(NetSocket,uint32_t& address,uint16_t& port)=0;
    virtual NetSocket Accept(NetSocket,uint32_t& address,uint16_t& port)=0;
    virtual int Listen(NetSocket,int backlog)=0;
    virtual int Connect(NetSocket,uint32_t address,uint16_t port)=0;
    virtual int SelectRead(NetSocket)=0;
    virtual int Receive(NetSocket,char* data,int length)=0;
    virtual int Send(NetSocket,const char* data,int length)=0;
    virtual int Shutdown(NetSocket,int how)=0;
    virtual void Signal(void* event)=0;
    virtual int64_t Ticks()=0;
};

struct INetTCPSocket : gpg::Stream {
    ~INetTCPSocket() override=default;                                         // 0x4b0800, 0x4b0810
    virtual uint16_t LocalPort() const=0;
    virtual uint32_t PeerAddress() const=0;
    virtual uint16_t PeerPort() const=0;
};

struct INetTCPServer {
    virtual ~INetTCPServer()=default;                                           // 0x4b0760
    virtual uint16_t LocalPort() const=0;
    virtual std::unique_ptr<INetTCPSocket> Accept()=0;
    virtual void Close()=0;
};

class CNetTCPBuf final : public INetTCPSocket {
public:
    CNetTCPBuf(NetTCPHost&,NetSocket);                                         // 0x4b0780
    ~CNetTCPBuf() override;                                                    // 0x4b07c0, 0x4b0830
    CNetTCPBuf(const CNetTCPBuf&)=delete;
    CNetTCPBuf& operator=(const CNetTCPBuf&)=delete;
    uint16_t LocalPort() const override;                                       // 0x4b0880
    uint32_t PeerAddress() const override;                                     // 0x4b08b0
    uint16_t PeerPort() const override;                                        // 0x4b08e0

    unsigned VirtRead(char*,unsigned) override;                                // 0x4b0910
    unsigned VirtReadNonBlocking(char*,unsigned) override;                     // 0x4b0930
    bool VirtAtEnd() override { return mEnded; }                               // 0x4b0950
    bool VirtWrite(const char*,unsigned) override;                             // 0x4b0960
    bool VirtFlush() override;                                                 // 0x4b0a30
    bool VirtClose(Mode) override;                                             // 0x4b0a80

private:
    unsigned Read(char*,unsigned,bool blocking);                               // 0x4b0b00
    bool Ready() const;                                                        // 0x4b0c90
    NetTCPHost& mHost;
    NetSocket mSocket;
    unsigned mMode=ModeBoth;
    bool mEnded=false;
    static constexpr unsigned Capacity=2048;
    std::array<char,Capacity> mInput,mOutput;
};

class CNetTCPServerImpl final : public INetTCPServer {
public:
    CNetTCPServerImpl(NetTCPHost& host,NetSocket socket) : mHost(host),mSocket(socket) {}
    ~CNetTCPServerImpl() override { Close(); }                                 // 0x4b0e80
    CNetTCPServerImpl(const CNetTCPServerImpl&)=delete;
    CNetTCPServerImpl& operator=(const CNetTCPServerImpl&)=delete;
    uint16_t LocalPort() const override;                                       // 0x4b0f00
    std::unique_ptr<INetTCPSocket> Accept() override;                          // 0x4b0f30
    void Close() override;                                                     // 0x4b0fd0
private:
    NetTCPHost& mHost;
    NetSocket mSocket;
};

std::unique_ptr<INetTCPSocket> NET_TCPConnect(NetTCPHost&,uint32_t address,
                                               uint16_t port);                 // 0x4b0cf0
std::unique_ptr<INetTCPServer> NET_CreateTCPServer(NetTCPHost&,uint16_t port,
                                                   uint32_t address=0);        // 0x4b0ff0

} // namespace Moho
