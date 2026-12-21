#pragma once
#include "orig32.h"
#include <cstdlib>

namespace spawn32 {
using U=std::uint32_t;
struct Creation {
    U army,bp;
    float pose[7];
    unsigned char flag24,flag25,pad[2];
    int mode;
    U builder;
    unsigned char flag30,pad2[3];
    U data[5];
};
static_assert(sizeof(Creation)==0x48);

struct Capture {
    inline static Creation last{};
    inline static U calls=0,reply=0,allocated=0;
    static U __stdcall Construct(U memory,Creation* request) {
        if (allocated) std::abort();
        ++calls;
        allocated=memory;
        last=*request;
        return reply ? reply : memory;
    }
    static void Install(U result=0) {
        reply=result;
        HookJump(0x7958b0,reinterpret_cast<void*>(Construct));
    }
    static void Reset() {
        if (allocated) Call(0xefe003,{},{allocated});
        last={};
        allocated=calls=0;
    }
};
} // namespace spawn32
