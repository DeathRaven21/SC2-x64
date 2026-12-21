#pragma once
#include "gpg/fastvector.h"
#include <cstdint>
#include <memory>

namespace Moho {

// Secondary interface at +4 of the x86 UDP connector.
class INetNATTraversalHandler {
public:
    virtual void Prepare(gpg::fastvector<char>& packet) = 0;
    virtual void Queue(uint32_t address,uint16_t port,const char* bytes,unsigned count) = 0;
protected:
    ~INetNATTraversalHandler() = default;
};

class INetNATTraversalProvider {
public:
    virtual void Register(uint16_t localPort,
        const std::weak_ptr<INetNATTraversalHandler>& handler) = 0;
    virtual void OnDatagram(uint16_t localPort,uint32_t address,uint16_t port,
                            const char* bytes,unsigned count) = 0;
protected:
    ~INetNATTraversalProvider() = default;
};

void NET_RegisterNATReflection();                                             // 0x4a8660, 0x4a8f30

} // namespace Moho
