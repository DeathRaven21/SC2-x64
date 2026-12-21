#pragma once
#include "float_fixture.h"
#include <initializer_list>
#include <limits>

using U = std::uint32_t;
using Wide = std::uint64_t;
using Tick = std::int64_t;
using Small = std::uint16_t;

static void CheckAt(bool condition, int line) {
    if (!condition) {
        std::fprintf(stderr, "calendar failure at line %d\n", line);
        std::abort();
    }
}
#define Check(test) CheckAt((test), __LINE__)
static void Print(Wide bits) { floats::Print(bits); }
inline U Lo(Wide value) { return U(value); }
inline U Hi(Wide value) { return U(value >> 32); }
static Wide RandomBits(floats::Random& r) {
    Wide high = r.Next();
    return (high << 32) | r.Next();
}
