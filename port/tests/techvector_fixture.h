#pragma once
#include "researchvec_fixture.h"
#include <string>

namespace techvector {
using namespace researchvec;
inline std::string Name(U seed,U i) {
    return std::string((seed+i)%2 ? "T":"Technology definition ")+std::to_string(seed^i);
}
inline void DumpItem(U key,const char* name,U flags) {
    Show(key);
    std::printf("%s ",name);
    Show(flags);
}
} // namespace techvector
