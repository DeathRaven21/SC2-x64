#pragma once
#include <cstddef>
#include <stdexcept>

namespace Moho {
// Vector limits use the original x86 record widths even when an element
// holds one or more native pointers.
template<std::size_t slotBytes>
constexpr std::size_t SimVectorCount(std::size_t n) {
    if (n>0xffffffffu/slotBytes) throw std::length_error("vector<T> too long");
    return n;
}

// Capacity when appending to a full vector. If growing by half exceeds
// the original extent, reserve just the single requested element.
template<std::size_t slotBytes>
constexpr std::size_t SimVectorAppendCapacity(std::size_t old) {
    constexpr auto limit=0xffffffffu/slotBytes;
    if (old>=limit) throw std::length_error("vector<T> too long");
    const auto extra=old/2;
    return extra && extra<=limit-old ? old+extra : old+1;
}
} // namespace Moho
