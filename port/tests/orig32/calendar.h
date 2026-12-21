#pragma once
#include "orig32.h"
#include <ctime>
#include <cstring>

namespace calendar32 {

// Supply deterministic Windows FILETIME input and the host CRT's UTC
// breakdown. All Julian-day and timeout arithmetic runs in the image.
inline std::uint64_t fileTime;
inline unsigned reads;
inline void __stdcall GetFileTime(void* dst) {
    ++reads;
    std::memcpy(dst, &fileTime, sizeof fileTime);
}
inline std::tm* __cdecl Utc(const __time64_t* value) { return ::_gmtime64(value); }

inline void Prepare() {
    SetImport(0x10c55b0, reinterpret_cast<void*>(&GetFileTime));
    HookJump(0xefe585, reinterpret_cast<void*>(&Utc));
}

inline std::int64_t Current() {
    std::int64_t out{};
    Call(0x40bbb0, {}, {P(&out), 0x40c1b0});
    return out;
}
} // namespace calendar32
