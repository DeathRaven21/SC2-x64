#pragma once
#include "bvser.h"
#include "blueprint.h"

namespace cmd32 {
using U=uint32_t;
inline void RegisterCommand() { Call(0x106b1a0); Call(0x106b1c0); }
inline void ReleaseCommand() { Call(0x10a2f30); Call(0x10a2f20); }

struct alignas(8) Command {
    U values[38]{};
    explicit Command(U type) {
        if (Call(0x602d50,{P(this),0,type})!=P(this)) std::abort();
    }
    Command(const Command&)=delete;
    ~Command() { Call(0x62c810,{0,0,0,0,P(this)}); }
};
} // namespace cmd32
