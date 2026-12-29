#pragma once
#include "engine_stats.h"
#include "../float_fixture.h"
#include <cstdarg>
#include <string>
#include <windows.h>

namespace stats32 {

inline void Init(Text& t,const char* s) {
    t.capacity=15; t.size=0; t.small[0]=0;
    Call(0x405770,{0,P(&t)},{P(s),U(std::strlen(s))});
}
inline std::string Take(Text& t) {
    std::string result(t.c_str(),t.size);
    Call(0x4034a0,{0,P(&t)});
    return result;
}
inline Node& GetFloat(Stats& stats,const char* key,bool alternate=false) {
    return *reinterpret_cast<Node*>(Call(alternate ? 0x41abd0 : 0x41a990,{},{P(&stats),P(key)}));
}
inline Node& GetString(Stats& stats,const char* key) {
    return *reinterpret_cast<Node*>(Call(0x41aab0,{},{P(&stats),P(key)}));
}
inline void SetText(Node& n,const char* s) {
    Text t{};
    Init(t,s);
    Call(0x41b2e0,{0,0,0,0,P(&n)},{P(&t)});
    Call(0x4034a0,{0,P(&t)});
}
inline void SetFloat(Node& n,float f,bool global=false) {
    if (global) *reinterpret_cast<U*>(0x18f7908)=P(&n);
    Call(global ? 0x41a960 : 0x41a920,{0,0,P(&n),0,P(&f)});
    if (global) *reinterpret_cast<U*>(0x18f7908)=0;
}
inline void SetInt(Node& n,int x) { Call(0x41a8f0,{0,0,P(&n),0,P(&x)}); }
inline void SetMode(Node& n,U mode) { Call(0x41b360,{0,0,P(&n),0,mode}); }
inline void SampleTree(Node& n,int frame) { Call(0x41bee0,{0,P(&n)},{U(frame)}); }
inline int __cdecl Format(char* dest,size_t count,const char* format,va_list args) {
    return _vsnprintf(dest,count,format,args);
}
inline int __cdecl HostAtoi(const char* s) { return std::atoi(s); }
inline double __cdecl HostAtof(const char* s) { return std::atof(s); }

inline void PrepareValues(bool classicNumbers=false) {
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
#ifndef SC2_TEST_GAME_PRINTF
    HookJump(0xf21edc,reinterpret_cast<void*>(Format));
#endif
    if (classicNumbers) return;
    HookJump(0xeff37c,reinterpret_cast<void*>(HostAtoi));
    HookJump(0xeff46c,reinterpret_cast<void*>(HostAtof));
}

} // namespace stats32
