#pragma once
#include "NetAddress.h"
#include "gpg/fastvector.h"
#include <memory>

namespace Moho {

using NetDatagram = gpg::fastvector_n<char,64>;

struct NetDatagramHost : NetSocketHost {
    virtual int Broadcast(NetSocket,bool on) = 0;
    virtual int SendTo(NetSocket,const char* bytes,int count,uint32_t address,uint16_t port) = 0;
    virtual int ReceiveFrom(NetSocket,char* bytes,int capacity,uint32_t& address,uint16_t& port) = 0;
    virtual void* CreateSocketEvent() = 0;
    virtual bool ResetSocketEvent(void*) = 0;
    virtual bool CloseSocketEvent(void*) = 0;
};

class INetDatagramSocket {
public:
    virtual ~INetDatagramSocket() = default;                                 // 0x4a71d0
    virtual void Send(const NetDatagram&,uint16_t port) = 0;
    virtual void Send(const NetDatagram&,uint32_t address,uint16_t port) = 0;
    virtual void Pull() = 0;
    virtual void* GetEvent() = 0;
};

class INetDatagramHandler {
public:
    // The datagram is valid only for this call.
    virtual void OnDatagram(const NetDatagram&,INetDatagramSocket&,
                            uint32_t address,uint16_t port) = 0;
protected:
    ~INetDatagramHandler() = default;
};

// The host and handler must outlive the returned socket.
std::unique_ptr<INetDatagramSocket> NET_OpenDatagramSocket(NetDatagramHost&,
    uint16_t port,INetDatagramHandler&);                                      // 0x4a7600

} // namespace Moho
