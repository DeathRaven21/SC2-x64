#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <string>

namespace bpptrtest {
using U=std::uint32_t;
inline void Check(bool value,unsigned line=__builtin_LINE(),const char* file=__builtin_FILE()) {
    if (!value) {
        std::fprintf(stderr,"%s:%u\n",file,line);
        std::abort();
    }
}
inline void Print(const std::string& text,const void* object) {
    if (!object) {
        Check(text=="NULL");
        std::puts("NULL");
        return;
    }
    const std::string prefix="[RBlueprint at 0x";
    Check(text.compare(0,prefix.size(),prefix)==0);
    char* after;
    Check(std::strtoull(text.c_str()+prefix.size(),&after,16)==reinterpret_cast<std::uintptr_t>(object));
    Check(std::string(after)=="]");
    std::puts("[RBlueprint at <ptr>]");
}
} // namespace bpptrtest
