#pragma once
#include "float_fixture.h"
#include <string>

static void CheckImpl(bool yes, const char* file, int line) {
    if (!yes) {
        std::fprintf(stderr, "%s line %d\n", file, line);
        std::abort();
    }
}
#define Check(x) CheckImpl((x), __FILE__, __LINE__)

static std::string Path(floats::Random& rng) {
    static const char* parts[] = {
        "Units", "units", "A", "A ", "AB", "a", "ab", "16 characters!!",
        "0123456789abcdef", "Factory", "class Moho::CTask", "Units*",
        "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
    };
    std::string path(rng.Next() % 3, '_');
    unsigned n = 1 + rng.Next() % 4;
    for (unsigned i = 0; i < n; ++i) {
        path += parts[rng.Next() % (sizeof parts / sizeof *parts)];
        path.append(i + 1 < n ? 1 + rng.Next() % 3 : rng.Next() % 3, '_');
    }
    return path;
}
