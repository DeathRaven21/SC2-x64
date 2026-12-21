#pragma once
#include "Message.h"
#include "NetStats.h"
#include <memory>

namespace Moho {

enum ENetProtocol : int {
    NETPROTO_None = 0,
    NETPROTO_TCP = 1,
    NETPROTO_UDP = 2,
    NETPROTO_SteamWorks = 4
};

void NET_RegisterProtocol();                                                // 0x4a6f40

class INetNATTraversalProvider;

// Slot order from the common null, Steam, TCP and UDP connector interface.
// Each connection remains owned by its connector.
class INetConnector {
public:
    virtual ~INetConnector() = default;                                      // 0x4a6b10
    virtual void Release() = 0;
    virtual ENetProtocol Protocol() const = 0;
    virtual uint16_t LocalPort() const = 0;
    virtual INetConnection* Connect(uint64_t steamId) = 0;
    virtual INetConnection* Connect(uint32_t address,uint16_t port) = 0;
    virtual bool Pending(uint64_t& steamId) = 0;
    virtual bool Pending(uint32_t& address,uint16_t& port) = 0;
    virtual INetConnection* Accept(uint64_t steamId) = 0;
    virtual INetConnection* Accept(uint32_t address,uint16_t port) = 0;
    virtual void Reject(uint64_t steamId) = 0;
    virtual void Reject(uint32_t address,uint16_t port) = 0;
    virtual void Send(const CMessage&,INetConnection*) = 0;
    virtual void Poll() = 0;
    virtual void Dispatch() = 0;
    virtual void SetEvent(void* event) = 0;
    virtual void Dump() {}                                                    // 0x4a6b00
    virtual NetStats GetStats(int milliseconds) = 0;
    virtual std::weak_ptr<INetConnector> Self() const = 0;
};

class CNetNullConnector : public INetConnector {
public:
    void Release() override { delete this; }                                  // 0x4a6b50
    ENetProtocol Protocol() const override { return NETPROTO_None; }           // 0x4a6b60
    uint16_t LocalPort() const override { return 0; }                          // 0x4a6b70
    INetConnection* Connect(uint64_t) override { return nullptr; }             // 0x4a6bc0
    INetConnection* Connect(uint32_t,uint16_t) override { return nullptr; }    // 0x4a6b80
    bool Pending(uint64_t&) override { return false; }                         // 0x4a6bd0
    bool Pending(uint32_t&,uint16_t&) override { return false; }               // 0x4a6b90
    INetConnection* Accept(uint64_t) override { return nullptr; }              // 0x4a6be0
    INetConnection* Accept(uint32_t,uint16_t) override { return nullptr; }     // 0x4a6ba0
    void Reject(uint64_t) override {}                                         // 0x4a6bf0
    void Reject(uint32_t,uint16_t) override {}                                // 0x4a6bb0
    void Send(const CMessage&,INetConnection*) override {}                     // 0x4a6c00
    void Poll() override {}                                                   // 0x4a6c10
    void Dispatch() override {}                                               // 0x4a6c20
    void SetEvent(void*) override {}                                          // 0x4a6c30
    NetStats GetStats(int) override { return {}; }                            // 0x4a6c40
    std::weak_ptr<INetConnector> Self() const override { return mSelf; }       // 0x4a6c70
private:
    std::weak_ptr<INetConnector> mSelf;
};

// The host controls connector lifetime. The factory returns only the weak
// handle obtained from the selected connector.
struct NetConnectorFactory {
    virtual ~NetConnectorFactory() = default;
    virtual INetConnector* CreateTCP(uint16_t port) = 0;
    virtual INetConnector* CreateUDP(uint16_t port,
        const std::weak_ptr<INetNATTraversalProvider>& provider) = 0;
    virtual INetConnector* CreateSteam() = 0;
};

std::weak_ptr<INetConnector> NET_CreateConnector(NetConnectorFactory&,
    ENetProtocol,uint16_t port,
    const std::weak_ptr<INetNATTraversalProvider>& provider = {});           // 0x4a6ce0

} // namespace Moho
