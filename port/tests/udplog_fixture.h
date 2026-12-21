#pragma once
#include "udp_fixture.h"

namespace udp {
inline U logCase=0,opens=0,closes=0;
inline constexpr U logHandle=0x1357531;
inline const char* LogTemp() {
    Show('t',logCase);
    if (logCase%8==1) return nullptr;
    return logCase%8==4?"":"synthetic\\temp";
}
inline int LogHost(char* name,int n) {
    UDP_CHECK(n==256);
    Show('n',n);
    if (logCase%8==2) return -1;
    std::strcpy(name,logCase%8==4?"a":"offline");
    return 0;
}
inline void* LogOpen(const char* path,const char* mode) {
    std::printf("open(%s,%s)",path,mode);
    if (logCase%8==3) return nullptr;
    ++opens;
    return reinterpret_cast<void*>(logHandle);
}
inline U LogSeconds() { return 0xe1123456u+logCase; }
inline void LogWrite(void* handle,const void* data,U size,U count) {
    UDP_CHECK(uintptr_t(handle)==logHandle);
    Show('w',size,count);
    Bytes(static_cast<const char*>(data),size*count);
}
inline void LogClose(void* handle) {
    UDP_CHECK(uintptr_t(handle)==logHandle && ++closes==opens);
}
} // namespace udp
