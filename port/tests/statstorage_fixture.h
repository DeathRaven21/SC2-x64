#pragma once
#include "float_fixture.h"
#include <memory>
#include <string>

using U = std::uint32_t;
static void CheckAt(bool condition, int line) {
    if (!condition) {
        std::fprintf(stderr, "statstorage failure at line %d\n", line);
        std::abort();
    }
}
#define Check(test) CheckAt((test), __LINE__)
