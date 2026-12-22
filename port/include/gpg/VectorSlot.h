#pragma once
#include <cstddef>
#include <type_traits>

namespace gpg {
// The reflected vector's maximum count depends on the element's original
// in-memory width on x86. Zero leaves the native element limit in effect.
template<class T> inline constexpr std::size_t VectorSlotBytes=std::is_pointer_v<T>?4:0;
} // namespace gpg
