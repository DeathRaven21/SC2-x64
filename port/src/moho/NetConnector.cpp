#include "NetConnector.h"
#include "gpg/RType.h"

namespace Moho {

struct ENetProtocolTypeInfo final : gpg::REnumType {
    ENetProtocolTypeInfo() {
        gpg::RTYPE_Register(&typeid(ENetProtocol),this,".?AW4ENetProtocol@Moho@@");
    }
    const char* GetName() const override { return "ENetProtocol"; }            // 0x4a6fc0
    const void* IsEnumType() const override { return this; }
    void Init() override {                                                    // 0x4a6fa0, 0x4a7000
        mSize = sizeof(ENetProtocol);
        mPrefix = "NETPROTO_";
        AddEnum(StripPrefix("NETPROTO_None"),NETPROTO_None);
        AddEnum(StripPrefix("NETPROTO_TCP"),NETPROTO_TCP);
        AddEnum(StripPrefix("NETPROTO_UDP"),NETPROTO_UDP);
        AddEnum(StripPrefix("NETPROTO_SteamWorks"),NETPROTO_SteamWorks);
        Finish();
    }
};

void NET_RegisterProtocol() {
    static ENetProtocolTypeInfo protocol;
}

std::weak_ptr<INetConnector> NET_CreateConnector(NetConnectorFactory& host,
        ENetProtocol protocol,uint16_t port,
        const std::weak_ptr<INetNATTraversalProvider>& provider) {
    INetConnector* connector;
    switch (int(protocol)) {
    case NETPROTO_TCP:
        connector=host.CreateTCP(port);
        break;
    case NETPROTO_UDP:
    case 3: // Dispatched to UDP too, but never registered as an enum name.
        connector=host.CreateUDP(port,provider);
        break;
    case NETPROTO_SteamWorks:
        connector=host.CreateSteam();
        break;
    default:
        // The original allocates a null connector with an empty self handle
        // and discards the raw pointer. Preserve the handle without leaking.
        return CNetNullConnector{}.Self();
    }
    return connector ? connector->Self() : std::weak_ptr<INetConnector>{};
}

} // namespace Moho
