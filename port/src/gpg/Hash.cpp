#include "gpg/Hash.h"
#include <cstring>

namespace gpg {
uint32_t HashBytes(const void* data, unsigned length) {
    auto* p = static_cast<const uint8_t*>(data);
    uint32_t h = 0x7bef2693;
    while (length >= 4) {
        uint32_t word;
        std::memcpy(&word, p, 4);
        h = HashMix(h, word);
        p += 4;
        length -= 4;
    }
    while (length--) h = HashMix(h, *p++);
    return h;
}
}
