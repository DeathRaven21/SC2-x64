#pragma once
#include "orig32.h"
#include "../client_fixture.h"
#include <cstdarg>

namespace clients {
inline U& W(U p) { return *reinterpret_cast<U*>(p); }
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
inline U Slot(U p,U i) { return W(W(p)+4*i); }
inline std::int64_t ticks=3072;
inline int __stdcall Count(std::int64_t* p) { *p=ticks; return 1; }
inline int __stdcall Freq(std::int64_t* p) { *p=1024; return 1; }
inline U __stdcall Thread() { return 15; }
inline void __stdcall Epoch(std::int64_t* p) { *p=987650; }
inline int __cdecl Format(char* d,size_t n,const char* f,va_list args) { return _vsnprintf(d,n,f,args); }
inline void __cdecl WriteLog(const char* fmt,...) {
    char buf[2048]{};
    va_list ap;
    va_start(ap,fmt);
    if (std::strstr(fmt,"mEjectRequests[")) Log(fmt);
    else {
        _vsnprintf(buf,sizeof(buf)-1,fmt,ap);
        Log(buf);
    }
    va_end(ap);
}
inline void Init() {
    SetImport(0x10c5588,(void*)Thread);
    SetImport(0x10c5464,(void*)Count);
    SetImport(0x10c5468,(void*)Freq);
    SetImport(0x10c55b0,(void*)Epoch);
    HookJump(0xf21edc,(void*)Format);
    HookJump(0xb7d2b0,(void*)WriteLog);
}
inline void Message(U msg) {
    Packet(reinterpret_cast<const char*>(W(msg)),W(msg+4)-W(msg));
}
inline const char* String(U text) {
    return reinterpret_cast<const char*>(W(text+24)<16 ? text+4 : W(text+4));
}
inline std::string WaitText(U status) {
    U str[7]{};
    Check(Call(0x5db130,{},{status,P(str)})==P(str));
    std::string out(String(P(str)),str[5]);
    if (str[6]>=16) std::free(reinterpret_cast<void*>(str[1]));
    return out;
}
struct Host {
    U m;
    unsigned n;
    Host(unsigned count,int speed,bool allow) : n(count) {
        m=Call(0x5e03d0,{},{count,U(speed),U(allow),0,0});
        Check(m && W(m)==0x135f48c && Call(0x5db790,{0,m})==count);
        Check(W(m+0x468)==98765 && W(m+0x46c)==0);
    }
    Host(const Host&)=delete;
    ~Host() { Call(0x5ddd20,{0,m},{1}); }
    U C(U i) const { return Call(0x5db7a0,{0,m},{i}); }
    U MBeat(U fn) const {
        U b=0;
        Check(Call(fn,{0,m},{P(&b)})==P(&b));
        return b;
    }
    void Progress(bool ready,U dispatched,U available,U full,U partial) {
        Byte(m+0x481)=ready;
        W(m+0x484)=dispatched;
        W(m+0x488)=available;
        W(m+0x48c)=full;
        W(m+0x490)=partial;
    }
    void Set(U i,const State& s) {
        U c=C(i);
        W(c+0xac)=s.queued; W(c+0xb0)=s.dispatched;
        W(c+0xb4)=s.available; W(c+0xc8)=s.remote;
        Byte(c+0x54)=s.ready; Byte(c+0xcc)=s.pending; Byte(c+0xcd)=s.ejected;
        W(c+0xe0)=s.limit;
    }
    void Ack(U i,U j,U b) { W(W(C(i)+0xbc)+4*j)=b; }
    void Wait(U k) {
        U status[11]{};
        *reinterpret_cast<std::int64_t*>(m+0x18518)=ticks-(k%509)*7;
        Check(Call(0x5df940,{0,m},{P(status)})==P(status));
        std::printf(" %d:%u %s",Call(0x5de3f0,{0,m})&255,MBeat(0x5df340),WaitText(P(status)).c_str());
        U copy[11]{};
        Check(Call(0x5dfba0,{0,0,0,0,P(copy),P(status)})==P(copy));
        Check(WaitText(P(copy))==WaitText(P(status)));
        Call(0x5df080,{0,0,0,0,P(copy)});
        Call(0x5df080,{0,0,0,0,P(status)});
    }
};
} // namespace clients
