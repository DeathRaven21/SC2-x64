#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace tcpfixture {
// Give each fake socket nonzero high bits on 64-bit builds. Print an
// architecture-independent identifier only after checking the full handle.
inline NetSocket Handle(unsigned id) {
    return NetSocket(UINT64_C(0x1234567800000000)|id);
}
inline unsigned Id(NetSocket s) {
    if (s==InvalidSocket) return ~0u;
    unsigned id=unsigned(s);
    if (Handle(id)!=s) std::abort();
    return id;
}
inline void Bytes(const char* p,int length) {
    static constexpr char digits[]="0123456789abcdef";
    for (int i=0;i<length;++i) {
        unsigned b=static_cast<unsigned char>(p[i]);
        std::putchar(digits[b>>4]);
        std::putchar(digits[b&15]);
    }
    std::putchar(' ');
}

struct Probe : TCPHost {
    unsigned serial=0;
    unsigned next=1;
    int error=10061;
    uint16_t local=0,remote=0;
    uint32_t ip=0;
    unsigned fail=0;

    int Startup(uint16_t version) override {
        std::printf("init%u ",version);
        return fail==1;
    }
    int LastError() override { return error; }
    void Log(const char* text) override { std::printf("[%s] ",text); }
    NetSocket Socket(int family,int type,int protocol) override {
        std::printf("socket%d,%d,%d ",family,type,protocol);
        return fail==2 ? InvalidSocket : Handle(next++);
    }
    int Bind(NetSocket s,uint32_t a,uint16_t p) override {
        std::printf("bind%u,%08x,%u ",Id(s),a,p);
        local=p;
        return fail==3 ? -1 : 0;
    }
    int Nonblocking(NetSocket s,bool on) override {
        std::printf("nb%u,%d ",Id(s),on);
        return fail==6 ? -1 : 0;
    }
    int Close(NetSocket s) override { std::printf("close%u ",Id(s)); return 0; }
    int EventSelect(NetSocket s,void* event,int flags) override {
        std::printf("events%u,%u,%d ",Id(s),unsigned(uintptr_t(event)),flags);
        return 0;
    }
    int SocketName(NetSocket s,uint32_t& a,uint16_t& p) override {
        std::printf("local%u ",Id(s)); a=0; p=local; return 0;
    }
    int PeerName(NetSocket s,uint32_t& a,uint16_t& p) override {
        std::printf("peer%u ",Id(s)); a=ip; p=remote; return 0;
    }
    NetSocket Accept(NetSocket s,uint32_t& a,uint16_t& p) override {
        std::printf("accept%u ",Id(s)); a=ip; p=remote;
        return fail==5 ? InvalidSocket : Handle(next++);
    }
    int Listen(NetSocket s,int n) override {
        std::printf("listen%u,%d ",Id(s),n);
        return fail==4 ? -1 : 0;
    }
    int Connect(NetSocket s,uint32_t a,uint16_t p) override {
        std::printf("connect%u,%08x,%u ",Id(s),a,p);
        return fail==7 ? -1 : 0;
    }
    int SelectRead(NetSocket) override { std::abort(); }
    int Receive(NetSocket,char*,int) override { std::abort(); }
    int Send(NetSocket,const char*,int) override { std::abort(); }
    int Shutdown(NetSocket s,int how) override {
        std::printf("shutdown%u,%d ",Id(s),how);
        return 0;
    }
    void Signal(void* event) override { std::printf("signal%u ",unsigned(uintptr_t(event))); }
    int64_t Ticks() override { return 100000+serial; }
};
} // namespace tcpfixture
