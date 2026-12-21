#pragma once
#include "prefetch_wire.h"
#include <cstring>

namespace prefetchtest {
inline unsigned made,released;
inline unsigned Request(const char* type,const char* path) {
    if (!std::strcmp(path,"skip")) {
        std::printf("none[%s] ",type);
        return 0;
    }
    std::printf("+%u[%s,%s] ",++made,type,path);
    return made;
}
inline void Release(unsigned id) {
    std::printf("-%u ",id);
    ++released;
}
} // namespace prefetchtest
