#pragma once
#include <cstdint>

// Windows zlib ABI (https://zlib.net/manual.html). Pointers follow the
// target architecture, while uLong and uInt stay 32 bits on Windows.
namespace gpg::zlib {
struct State {
    const uint8_t* in;
    uint32_t availableIn, totalIn;
    uint8_t* out;
    uint32_t availableOut, totalOut;
    const char* message;
    void* internal;
    void* (*allocate)(void*, unsigned, unsigned);
    void (*release)(void*, void*);
    void* user;
    int type;
    uint32_t adler, reserved;
};
static_assert(sizeof(State) == (sizeof(void*) == 8 ? 88 : 56));
extern "C" {
__declspec(dllimport) const char* zlibVersion();
__declspec(dllimport) int inflateInit2_(State*, int, const char*, int);
__declspec(dllimport) int inflate(State*, int);
__declspec(dllimport) int inflateEnd(State*);
}
} // namespace gpg::zlib
