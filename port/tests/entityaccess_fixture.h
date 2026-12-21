#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cstring>

namespace entityaccess {
using U=std::uint32_t;
inline void Require(bool ok) { if (!ok) std::abort(); }
inline U Bits(float f) { U result; std::memcpy(&result,&f,4); return result; }
inline const char* Name(U i) {
    switch (i%4) {
    case 0: return nullptr;
    case 1: return "";
    case 2: return "uub0101";
    default: return "/units/long_name/unit.bp";
    }
}
inline void Description(const char* text,const void* address,U i) {
    char expected[128]{};
    auto value=static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(address));
    std::snprintf(expected,sizeof(expected),"Entity %s at %08llx",Name(i)?Name(i):"",value);
    Require(!std::strcmp(expected,text));
    // The two processes have independent address spaces.
    auto length=std::strstr(text," at ")-text;
    std::printf(" %.*s",int(length),text);
}
inline int Texture(U sample) { return int(sample*0x1101123u+7u); }
inline float Scale(U sample) { return (int(sample%211)-51)*.03125f; }
inline float Amount(U sample) { return (int(sample%41)-20)*.0625f; }
inline void Display(int type,bool unit,bool beam,bool agent,float scale,int texture,float delta) {
    std::printf(" %d %d%d%d %08x %08x %08x",type,unit,beam,agent,Bits(scale),unsigned(texture),Bits(delta));
}
inline void Calendar(const std::tm* tm) {
    Require(tm);
    std::printf("%d %d %d %d %d %d",tm->tm_year,tm->tm_mon,tm->tm_mday,tm->tm_hour,tm->tm_min,tm->tm_sec);
}
template<class Driver> int Run(int count) {
    Driver d;
    for (int i=0;i<count;++i) {
        d.Time(__time64_t(i)*17401253);
        for (int j=0;j<4;++j) d.Case(i,j);
        std::putchar('\n');
    }
    return 0;
}
} // namespace entityaccess
