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
#ifdef SC2_STATIC_ZLIB
#define SC2_ZLIB_API
#else
#define SC2_ZLIB_API __declspec(dllimport)
#endif
extern "C" {
SC2_ZLIB_API const char* zlibVersion();
SC2_ZLIB_API int inflateInit2_(State*, int, const char*, int);
SC2_ZLIB_API int inflate(State*, int);
SC2_ZLIB_API int inflateEnd(State*);
}
#undef SC2_ZLIB_API
} // namespace gpg::zlib
