#pragma once
#include <cstdint>
#include <string>

namespace Moho {

using NetSocket = uintptr_t;
inline constexpr NetSocket InvalidSocket = ~NetSocket(0);

const char* NET_DescribeError(int error);                                    // 0x4a7880

// Shared transport boundary. Handles are pointer-sized and IPv4 addresses
// and ports use host order. A host corresponds to one socket runtime.
class NetSocketHost {
public:
    virtual ~NetSocketHost() = default;
    virtual int Startup(uint16_t version) = 0;
    virtual int LastError() = 0;
    virtual void Log(const char* text) = 0;
    virtual NetSocket Socket(int family,int type,int protocol) = 0;
    virtual int Bind(NetSocket,uint32_t address,uint16_t port) = 0;
    virtual int Nonblocking(NetSocket,bool on) = 0;
    virtual int Close(NetSocket) = 0;
    virtual int EventSelect(NetSocket,void* event,int flags) = 0;

    bool Init();                                                             // 0x4a7830
    const char* Error() { return NET_DescribeError(LastError()); }
private:
    bool mStarted = false;
};

// Resolve the first result, convert its address and port to host order
// and release the host's result list before returning.
struct NetNameResolver {
    virtual ~NetNameResolver() = default;
    virtual int Resolve(const char* node,const char* service,int family,
        int type,int protocol,uint32_t& address,uint16_t& port) = 0;
    virtual std::string FormatError(int result) = 0;
};

// The two original formatters differ. The first passes signed, masked
// octets without shifting, as used in the transport diagnostic messages.
std::string NET_FormatAddress(uint32_t address);                             // 0x4a7b30
std::string NET_FormatIPv4(uint32_t address);                                // 0x4a7e80
uint32_t NET_ParseIPv4(const std::string& text);                             // 0x4a7ed0
bool NET_Resolve(NetSocketHost&,NetNameResolver&,const char* name,
                 uint16_t defaultPort,bool tcp,uint32_t& address,uint16_t& port); // 0x4a7bd0

} // namespace Moho
