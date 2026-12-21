#include "NetAddress.h"
#include "gpg/Str.h"
#include <cstdlib>
#include <cstring>

namespace Moho {

bool NetSocketHost::Init() {
    if (!mStarted) {
        if (Startup(0x101)!=0) {
            Log(gpg::STR_Printf("Net_Init(): WSAStartup failed: %s",Error()).c_str());
            return mStarted;
        }
        mStarted=true;
    }
    return mStarted;
}

const char* NET_DescribeError(int error) {
    switch (error) {
    case 0: return "NOERROR";
    case 10004: return "WSAEINTR";
    case 10009: return "WSAEBADF";
    case 10013: return "WSAEACCES";
    case 10014: return "WSAEFAULT";
    case 10022: return "WSAEINVAL";
    case 10024: return "WSAEMFILE";
    case 10035: return "WSAEWOULDBLOCK";
    case 10036: return "WSAEINPROGRESS";
    case 10037: return "WSAEALREADY";
    case 10038: return "WSAENOTSOCK";
    case 10039: return "WSAEDESTADDRREQ";
    case 10040: return "WSAEMSGSIZE";
    case 10041: return "WSAEPROTOTYPE";
    case 10042: return "WSAENOPROTOOPT";
    case 10043: return "WSAEPROTONOSUPPORT";
    case 10044: return "WSAESOCKTNOSUPPORT";
    case 10045: return "WSAEOPNOTSUPP";
    case 10046: return "WSAEPFNOSUPPORT";
    case 10047: return "WSAEAFNOSUPPORT";
    case 10048: return "WSAEADDRINUSE";
    case 10049: return "WSAEADDRNOTAVAIL";
    case 10050: return "WSAENETDOWN";
    case 10051: return "WSAENETUNREACH";
    case 10052: return "WSAENETRESET";
    case 10053: return "WSAECONNABORTED";
    case 10054: return "WSAECONNRESET";
    case 10055: return "WSAENOBUFS";
    case 10056: return "WSAEISCONN";
    case 10057: return "WSAENOTCONN";
    case 10058: return "WSAESHUTDOWN";
    case 10059: return "WSAETOOMANYREFS";
    case 10060: return "WSAETIMEDOUT";
    case 10061: return "WSAECONNREFUSED";
    case 10062: return "WSAELOOP";
    case 10063: return "WSAENAMETOOLONG";
    case 10064: return "WSAEHOSTDOWN";
    case 10065: return "WSAEHOSTUNREACH";
    case 10066: return "WSAENOTEMPTY";
    case 10067: return "WSAEPROCLIM";
    case 10068: return "WSAEUSERS";
    case 10069: return "WSAEDQUOT";
    case 10070: return "WSAESTALE";
    case 10071: return "WSAEREMOTE";
    case 10091: return "WSASYSNOTREADY";
    case 10092: return "WSAVERNOTSUPPORTED";
    case 10093: return "WSANOTINITIALISED";
    case 10101: return "WSAEDISCON";
    case 11001: return "WSAHOST_NOT_FOUND";
    case 11002: return "WSATRY_AGAIN";
    case 11003: return "WSANO_RECOVERY";
    case 11004: return "WSANO_DATA";
    default: return "UNKNOWN";
    }
}

std::string NET_FormatAddress(uint32_t address) {
    return gpg::STR_Printf("%d.%d.%d.%d",int32_t(address&0xff000000u),
        int(address&0xff0000u),int(address&0xff00u),int(address&0xffu));
}

std::string NET_FormatIPv4(uint32_t address) {
    return gpg::STR_Printf("%d.%d.%d.%d",int(address>>24),int((address>>16)&255),
                           int((address>>8)&255),int(address&255));
}

uint32_t NET_ParseIPv4(const std::string& text) {
    const char* cursor=text.c_str();
    std::string token;
    uint32_t result=0;
    while (gpg::STR_GetToken(&cursor,".",&token)) {
        result=(result<<8)|uint32_t(std::strtol(token.c_str(),nullptr,10));
    }
    return result;
}

bool NET_Resolve(NetSocketHost& host,NetNameResolver& resolver,const char* name,
                 uint16_t defaultPort,bool tcp,uint32_t& address,uint16_t& port) {
    // The resolver path falls through even when startup reports failure.
    host.Init();
    std::string node,service;
    if (const char* colon=std::strrchr(name,':')) {
        node.assign(name,colon);
        service=colon+1;
    } else {
        node=name;
        service=gpg::STR_Printf("%d",int(defaultPort));
    }
    uint32_t resolvedAddress=0;
    uint16_t resolvedPort=0;
    int result=resolver.Resolve(node.c_str(),service.c_str(),2,tcp?1:2,tcp?6:17,
                                resolvedAddress,resolvedPort);
    if (result!=0) {
        host.Log(gpg::STR_Printf("getaddrinfo(%s,%s) failed: %s [ret=%d]",node.c_str(),
            service.c_str(),resolver.FormatError(result).c_str(),result).c_str());
        return false;
    }
    address=resolvedAddress;
    port=resolvedPort;
    return true;
}

} // namespace Moho
