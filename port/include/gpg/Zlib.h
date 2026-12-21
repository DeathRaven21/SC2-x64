#pragma once
#include <cstdint>

// Win64 ABI of zlib (https://zlib.net/manual.html). The project supplies
// zlib1.dll with MinGit. These are declarations only, no compressor code.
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
static_assert(sizeof(State) == 88);
extern "C" {
__declspec(dllimport) const char* zlibVersion();
__declspec(dllimport) int inflateInit2_(State*, int, const char*, int);
__declspec(dllimport) int inflate(State*, int);
__declspec(dllimport) int inflateEnd(State*);
}
} // namespace gpg::zlib
