#include "NetDatagram.h"
#include "gpg/Str.h"
#include <climits>
#include <cstring>
#include <stdexcept>

namespace Moho {

class CNetDatagramSocketImpl final : public INetDatagramSocket {
public:
    CNetDatagramSocketImpl(NetDatagramHost& host,INetDatagramHandler& handler,NetSocket socket)
        : mHost(host),mHandler(handler),mSocket(socket) {}
    ~CNetDatagramSocketImpl() override {                                      // 0x4a72e0
        mHost.Close(mSocket);
        if (mEvent) mHost.CloseSocketEvent(mEvent);
    }
    void Send(const NetDatagram& packet,uint16_t port) override {             // 0x4a7360
        Send(packet,UINT32_MAX,port);
    }
    void Send(const NetDatagram& packet,uint32_t address,uint16_t port) override { // 0x4a7380
        if (packet.size()>INT_MAX) throw std::length_error("datagram exceeds transport length");
        const int count=int(packet.size());
        const int sent=mHost.SendTo(mSocket,packet.begin(),count,address,port);
        if (sent<0) {
            mHost.Log(gpg::STR_Printf("CNetDatagramSocketImpl::Send: send() failed: %s",
                                     mHost.Error()).c_str());
        } else if (sent<count) {
            mHost.Log(gpg::STR_Printf(
                "CNetDatagramSocketImpl::Send: msg truncated, only %d of %d bytes sent.",
                sent,count).c_str());
        }
    }
    void Pull() override {                                                   // 0x4a7430
        if (mEvent) mHost.ResetSocketEvent(mEvent);
        char bytes[2048];
        for (;;) {
            uint32_t address=0;
            uint16_t port=0;
            const int count=mHost.ReceiveFrom(mSocket,bytes,sizeof(bytes),address,port);
            if (count<0) break;
            if (count>int(sizeof(bytes))) throw std::length_error("invalid datagram receive count");
            NetDatagram packet;
            packet.resize(size_t(count),0);
            std::memcpy(packet.begin(),bytes,size_t(count));
            mHandler.OnDatagram(packet,*this,address,port);
        }
        if (mHost.LastError()!=10035) {
            mHost.Log(gpg::STR_Printf("CNetBroadcastSocketImpl::Pull: recv() failed: %s",
                                     mHost.Error()).c_str());
        }
    }
    void* GetEvent() override {                                              // 0x4a75d0
        if (!mEvent) {
            mEvent=mHost.CreateSocketEvent();
            mHost.EventSelect(mSocket,mEvent,1);
        }
        return mEvent;
    }
private:
    NetDatagramHost& mHost;
    INetDatagramHandler& mHandler;
    NetSocket mSocket;
    void* mEvent=nullptr;
};

std::unique_ptr<INetDatagramSocket> NET_OpenDatagramSocket(NetDatagramHost& host,
        uint16_t port,INetDatagramHandler& handler) {
    if (!host.Init()) return {};
    const NetSocket socket=host.Socket(2,2,17);
    if (socket==InvalidSocket) {
        host.Log(gpg::STR_Printf("NET_OpenDatagramSocket: socket() failed: %s",host.Error()).c_str());
        return {};
    }
    struct Pending {
        NetDatagramHost& host;
        NetSocket socket;
        ~Pending() { if (socket!=InvalidSocket) host.Close(socket); }
    } pending{host,socket};

    if (host.Broadcast(socket,true)==-1) {
        host.Log(gpg::STR_Printf("NET_OpenDatagramSocket: setsockopt(SO_BROADCAST) failed : %s",
                                 host.Error()).c_str());
        return {};
    }
    if (host.Nonblocking(socket,true)==-1) {
        host.Log(gpg::STR_Printf("NET_OpenDatagramSocket: ioctlsocket(FIONBIO) failed: %s",
                                 host.Error()).c_str());
        return {};
    }
    if (host.Bind(socket,0,port)==-1) {
        host.Log(gpg::STR_Printf("NET_OpenDatagramSocket: bind() failed: %s",host.Error()).c_str());
        return {};
    }
    auto result=std::make_unique<CNetDatagramSocketImpl>(host,handler,socket);
    pending.socket=InvalidSocket;
    return result;
}

} // namespace Moho
