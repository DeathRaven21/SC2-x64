#pragma once
#include "orig32.h"

namespace taskcounts32 {

// None of the CRT's lock tables were initialized in this single-threaded
// runner. Let the original type_info::name and __unDName run normally
// except for acquiring and releasing their two CRT locks.
static int __cdecl SingleThreadedLock(int) { return 1; }
inline void Prepare() {
    HookJump(0xf16391, reinterpret_cast<void*>(&SingleThreadedLock));
    HookJump(0xf16454, reinterpret_cast<void*>(&SingleThreadedLock));
    HookJump(0xf16362, reinterpret_cast<void*>(&SingleThreadedLock));
}

inline int Count(uint32_t fn) {
    auto* value = reinterpret_cast<int*>(Call(fn) + 0x24);
    return *value;
}

} // namespace taskcounts32
