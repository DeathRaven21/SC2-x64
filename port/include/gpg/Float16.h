#pragma once
#include <cstdint>
#include <cstring>

namespace gpg::gal {

// D3DXFloat32To16Array(value, 1) in SC2's 32-bit d3dx9_42. The x64 DLL
// differs near exponent boundaries, for subnormals and for positive NaNs.
// Overflow, infinity and NaNs all saturate to 0x7fff plus the sign bit.
inline uint16_t FloatToHalf(float value) {
    uint32_t bits;
    std::memcpy(&bits, &value, sizeof bits);
    const uint32_t sign = (bits >> 16) & 0x8000;
    uint32_t magnitude = bits & 0x7fffffff;
    if (magnitude > 0x47ffefff) return uint16_t(sign | 0x7fff);
    const uint32_t exponent = magnitude >> 23;
    if (exponent < 102) return uint16_t(sign);
    if (exponent < 113) {
        // Shift before rounding. Discarded low bits do not affect ties.
        magnitude = ((magnitude & 0x7fffff) | 0x800000) >> (113 - exponent);
    } else {
        magnitude -= 112u << 23;
    }
    magnitude += 0xfff + ((magnitude >> 13) & 1);
    return uint16_t(sign | (magnitude >> 13));
}

} // namespace gpg::gal
