#pragma once
#include "float_fixture.h"
#include <vector>

namespace batchtest {
using U = uint32_t;
using Byte = unsigned char;
using Bytes = std::vector<Byte>;
static void Check(bool ok) { if (!ok) std::abort(); }
static void Dump(const void* data, std::size_t n) {
    static const char hex[] = "0123456789abcdef";
    const auto* p = static_cast<const Byte*>(data);
    for (std::size_t i = 0; i < n; ++i) {
        std::putchar(hex[p[i] >> 4]);
        std::putchar(hex[p[i] & 15]);
    }
    std::putchar(' ');
}
} // namespace batchtest
