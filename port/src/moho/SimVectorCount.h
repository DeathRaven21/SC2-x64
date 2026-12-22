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
} // namespace Moho
