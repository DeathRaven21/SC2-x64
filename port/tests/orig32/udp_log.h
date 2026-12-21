#pragma once
#include "net_udp.h"
#include "../udplog_fixture.h"

namespace udp {
inline const char* __cdecl TempEnv(const char* key) {
    UDP_CHECK(std::strcmp(key,"TEMP")==0);
    return LogTemp();
}
inline int __stdcall HostName(char* name,int capacity) { return LogHost(name,capacity); }
inline Q __cdecl Clock(void* dest) {
    UDP_CHECK(!dest);
    return Q(LogSeconds())|(Q(0x12345678)<<32);
}
inline U __cdecl WriteLog(const void* data,U size,U count,void* handle) {
    LogWrite(handle,data,size,count);
    return count;
}
inline void __cdecl Logger(const char* fmt,...) {
    if (std::strstr(fmt,"%TEMP%")) return Logging(fmt);
    char buf[512];
    va_list args;
    va_start(args,fmt);
    int n=std::vsnprintf(buf,sizeof(buf),fmt,args);
    va_end(args);
    UDP_CHECK(n>=0 && size_t(n)<sizeof(buf));
    Logging(buf);
}
inline void PrepareLog() {
    HookJump(0xf00f47,Fn(TempEnv));
    SetImport(0x10c5974,Fn(HostName));
    HookJump(0xf0124c,Fn(LogOpen));
    HookJump(0xf012b6,Fn(Clock));
    HookJump(0xf01469,Fn(WriteLog));
    HookJump(0xb7d2b0,Fn(Logger));
}
inline void EnableLog(bool enable) { Set<uint8_t>(0x18ca497,0,uint8_t(enable)); }
inline bool LogEnabled() { return Get<uint8_t>(0x18ca497,0)!=0; }
inline void CloseLog() {
    if (W(owner+0x180a8)) {
        LogClose(reinterpret_cast<void*>(W(owner+0x180a8)));
        W(owner+0x180a8)=0;
    }
    EnableLog(false);
}
} // namespace udp
