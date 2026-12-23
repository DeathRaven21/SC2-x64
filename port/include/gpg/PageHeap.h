#pragma once
#include <cstddef>

namespace gpg {

// The game's byte allocator uses 44 small size classes and page-sized
// large blocks. Callers can request four-byte blocks, so this is separate
// from the C++ runtime's globally aligned operator new.
class PageHeap {
public:
    static constexpr unsigned ClassCount=44;
    static constexpr std::size_t PageSize=4096;
    static unsigned ClassIndex(int bytes);                                     // 0xbbb950
    static unsigned ClassSize(unsigned index);
    static std::size_t FreeBin(std::size_t pages);                             // 0xbbb940
    struct Statistics {
        std::size_t reserved,committed,provided,available,used;
    };
    using Observer=void (*)(bool releasing,std::size_t bytes,void* address);
    static void Observe(Observer);                                             // 0xbbca70
    static Statistics Stats();                                                // 0xbbca20
    static std::size_t CachedBytes();
    static void DetachThread();                                               // 0xbbc710, 0xbbcad0

    static void* Allocate(std::size_t bytes);                                   // 0xbbb780, 0xbbc7a0
    static void* AllocateZero(std::size_t count,std::size_t size);              // 0xbbb790, 0xbbb7c0
    static void* Reallocate(void*,std::size_t bytes);                          // 0xbbb800
    static void* ReallocateArray(void*,std::size_t count,std::size_t size);    // 0xbbb8e0
    static void* ResizeInPlace(void*,std::size_t bytes);                       // 0xbbb8b0
    static std::size_t Size(const void*);                                      // 0xbbb8a0, 0xbbc9d0
    static void Free(void*);                                                   // 0xbbb770,0xbbb7f0,0xbbc8a0
};
} // namespace gpg
