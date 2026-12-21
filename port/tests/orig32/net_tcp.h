#pragma once
#include "net_socket.h"

namespace tcp32 {
using net32::U;
using net32::NetSocket;
using net32::InvalidSocket;
using net32::SockAddr;
using net32::Swap16;
using net32::Swap32;

struct TCPHost : net32::Host {
    virtual int SocketName(NetSocket,U&,uint16_t&)=0;
    virtual int PeerName(NetSocket,U&,uint16_t&)=0;
    virtual NetSocket Accept(NetSocket,U&,uint16_t&)=0;
    virtual int Listen(NetSocket,int)=0;
    virtual int Connect(NetSocket,U,uint16_t)=0;
    virtual int SelectRead(NetSocket)=0;
    virtual int Receive(NetSocket,char*,int)=0;
    virtual int Send(NetSocket,const char*,int)=0;
    virtual int Shutdown(NetSocket,int)=0;
    virtual void Signal(void*)=0;
    virtual int64_t Ticks()=0;
};

namespace detail {
inline TCPHost& Get() { return *static_cast<TCPHost*>(net32::current); }
inline void SetAddress(SockAddr* out,int* len,U address,uint16_t port) {
    if (!out && !len) return;
    if (!out || !len || *len!=16) std::abort();
    *out={2,Swap16(port),Swap32(address),{}};
}
inline int __stdcall SocketName(NetSocket s,SockAddr* out,int* len) {
    U ip=0;
    uint16_t port=0;
    int rc=Get().SocketName(s,ip,port);
    SetAddress(out,len,ip,port);
    return rc;
}
inline int __stdcall PeerName(NetSocket s,SockAddr* out,int* len) {
    U ip=0;
    uint16_t port=0;
    int rc=Get().PeerName(s,ip,port);
    SetAddress(out,len,ip,port);
    return rc;
}
inline NetSocket __stdcall Accept(NetSocket s,SockAddr* out,int* len) {
    U ip=0;
    uint16_t port=0;
    auto accepted=Get().Accept(s,ip,port);
    SetAddress(out,len,ip,port);
    return accepted;
}
inline int __stdcall Listen(NetSocket s,int backlog) { return Get().Listen(s,backlog); }
inline int __stdcall Connect(NetSocket s,const SockAddr* peer,int len) {
    if (!peer || len!=16 || peer->family!=2) std::abort();
    return Get().Connect(s,Swap32(peer->address),Swap16(peer->port));
}
inline int __stdcall Select(int count,U* read,void* write,void* except,const int* timeout) {
    if (count!=1 || !read || read[0]!=1 || write || except || !timeout || timeout[0] || timeout[1])
        std::abort();
    return Get().SelectRead(read[1]);
}
inline int __stdcall Receive(NetSocket s,char* data,int len,int flags) {
    if (flags || len<0) std::abort();
    return Get().Receive(s,data,len);
}
inline int __stdcall Send(NetSocket s,const char* data,int len,int flags) {
    if (flags || len<0) std::abort();
    return Get().Send(s,data,len);
}
inline int __stdcall Shutdown(NetSocket s,int how) { return Get().Shutdown(s,how); }
inline int __stdcall Signal(void* event) { Get().Signal(event); return 1; }
inline int64_t __cdecl Ticks() { return Get().Ticks(); }
} // namespace detail

inline void RedirectTCP(TCPHost& host) {
    net32::Redirect(host);
    SetImport(0x10c5970,reinterpret_cast<void*>(detail::SocketName));
    SetImport(0x10c596c,reinterpret_cast<void*>(detail::PeerName));
    SetImport(0x10c59f4,reinterpret_cast<void*>(detail::Accept));
    SetImport(0x10c59f0,reinterpret_cast<void*>(detail::Listen));
    SetImport(0x10c5958,reinterpret_cast<void*>(detail::Connect));
    SetImport(0x10c595c,reinterpret_cast<void*>(detail::Select));
    SetImport(0x10c5960,reinterpret_cast<void*>(detail::Receive));
    SetImport(0x10c5968,reinterpret_cast<void*>(detail::Send));
    SetImport(0x10c5964,reinterpret_cast<void*>(detail::Shutdown));
    SetImport(0x10c55b4,reinterpret_cast<void*>(detail::Signal));
    HookJump(0xb81330,reinterpret_cast<void*>(detail::Ticks));
}
} // namespace tcp32
