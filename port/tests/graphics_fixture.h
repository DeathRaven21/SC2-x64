#pragma once
#include "float_fixture.h"
#include <initializer_list>

struct Parameters {
    unsigned topology, count, x, y, z, format;
    int base;
};
static void Words(std::initializer_list<unsigned> v) {
    for (auto w : v) floats::Print(w);
    std::putchar('\n');
}
static void StringData(const char* s, const char* begin, const char* end, long owners) {
    std::printf("%s %ld ",s,owners);
    if (begin) {
        std::printf("%d ",int(end - begin));
        for (auto p = begin; p < end; ++p) std::printf("%02x", unsigned(uint8_t(*p)));
    }
    std::putchar('\n');
}
