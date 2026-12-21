#pragma once
#include "orig32.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>

namespace net32 {
using U=uint32_t;
using NetSocket=U;
inline constexpr NetSocket InvalidSocket=~U(0);

struct SockAddr {
    uint16_t family,port;
    U address;
    unsigned char padding[8];
};
static_assert(sizeof(SockAddr)==16);

inline uint16_t __stdcall Swap16(uint16_t x) { return uint16_t((x<<8)|(x>>8)); }
inline U __stdcall Swap32(U x) { return __builtin_bswap32(x); }

// Map the subset shared between transports to the same host-order values
// as the portable interface. Any further imports are supplied by the test.
struct Host {
    virtual ~Host()=default;
    virtual int Startup(uint16_t version)=0;
    virtual int LastError()=0;
    virtual void Log(const char* text)=0;
    virtual NetSocket Socket(int family,int type,int protocol)=0;
    virtual int Bind(NetSocket,uint32_t address,uint16_t port)=0;
    virtual int Nonblocking(NetSocket,bool on)=0;
    virtual int Close(NetSocket)=0;
    virtual int EventSelect(NetSocket,void* event,int flags)=0;
};
inline Host* current=nullptr;

namespace detail {
inline int __stdcall Startup(uint16_t version,void* data) {
    if (!data) std::abort();
    return current->Startup(version);
}
inline int __stdcall LastError() { return current->LastError(); }
inline NetSocket __stdcall Socket(int family,int type,int protocol) {
    return current->Socket(family,type,protocol);
}
inline int __stdcall Bind(NetSocket s,const SockAddr* a,int size) {
    if (size!=16 || a->family!=2) std::abort();
    return current->Bind(s,Swap32(a->address),Swap16(a->port));
}
inline int __stdcall Nonblocking(NetSocket s,U op,const U* value) {
    if (op!=0x8004667eu || *value>1) std::abort();
    return current->Nonblocking(s,*value!=0);
}
inline int __stdcall Close(NetSocket s) { return current->Close(s); }
inline int __stdcall EventSelect(NetSocket s,void* event,int flags) {
    return current->EventSelect(s,event,flags);
}
inline void __cdecl Log(const char* format,...) {
    char buf[4096]{};
    va_list args;
    va_start(args,format);
    int n=std::vsnprintf(buf,sizeof(buf),format,args);
    va_end(args);
    if (n<0 || size_t(n)>=sizeof(buf)) std::abort();
    current->Log(buf);
}
inline int __cdecl Print(char* out,size_t size,const char* format,va_list args) {
    return _vsnprintf(out,size,format,args);
}
} // namespace detail

inline void Redirect(Host& host) {
    current=&host;
    *reinterpret_cast<unsigned char*>(0x18ca477)=0;
    SetImport(0x10c5980,reinterpret_cast<void*>(&detail::Close));
    SetImport(0x10c5988,reinterpret_cast<void*>(&Swap16));
    SetImport(0x10c598c,reinterpret_cast<void*>(&Swap32));
    SetImport(0x10c599c,reinterpret_cast<void*>(&detail::LastError));
    SetImport(0x10c59a0,reinterpret_cast<void*>(&Swap16));
    SetImport(0x10c59a4,reinterpret_cast<void*>(&Swap32));
    SetImport(0x10c59ac,reinterpret_cast<void*>(&detail::EventSelect));
    SetImport(0x10c59b0,reinterpret_cast<void*>(&detail::Socket));
    SetImport(0x10c59b8,reinterpret_cast<void*>(&detail::Nonblocking));
    SetImport(0x10c59bc,reinterpret_cast<void*>(&detail::Bind));
    SetImport(0x10c59c0,reinterpret_cast<void*>(&detail::Startup));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(&detail::Log));
    HookJump(0xf21edc,reinterpret_cast<void*>(&detail::Print));
}

} // namespace net32
