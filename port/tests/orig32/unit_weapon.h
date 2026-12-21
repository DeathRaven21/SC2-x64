#pragma once
#include "bvser.h"

namespace weaponunit32 {
using namespace bvser32;
struct Weapon {
    U words[0x1a0/4]{0x137b048};
    Weapon() { words[4]=0x137b050; }
    U Obj() const { return P(words); }
};
inline void Register() {
    // ScriptObject and command task setup must precede this call.
    for (U f:{0x406860,0x10663a0,0x7dceb0,0xb661b0}) Call(f);
}
} // namespace weaponunit32
