#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace dispatchmap {
using U=std::uint32_t;
inline void Check(bool ok,unsigned line=__builtin_LINE(),const char* file=__builtin_FILE()) {
    if (!ok) {
        std::fprintf(stderr,"%s:%u\n",file,line);
        std::abort();
    }
}
inline void Pointer(const std::string& text,const void* address,bool task) {
    if (!address) {
        Check(text=="NULL");
        std::printf("NULL ");
        return;
    }
    const std::string prefix=task?"[CCommandTask at 0x":"[CUnitCommand at 0x";
    Check(text.compare(0,prefix.size(),prefix)==0);
    char* end;
    Check(std::strtoull(text.c_str()+prefix.size(),&end,16)==reinterpret_cast<std::uintptr_t>(address));
    Check(std::string(end)=="]");
    std::printf("%s<ptr>] ",prefix.c_str());
}
} // namespace dispatchmap
