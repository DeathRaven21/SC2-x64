#pragma once
#include <cstdint>

namespace gpg {
// 0xb76b70
inline uint32_t HashMix(uint32_t h, uint32_t value) {
    h = (h ^ value) * 0x106d643du;
    return h ^ (h >> 13);
}
// 0xb7c7a0 (ecx = unaligned data, edx = byte count).
uint32_t HashBytes(const void* data, unsigned length);
}
