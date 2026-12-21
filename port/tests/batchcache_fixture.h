#pragma once
#include "batchtex_fixture.h"
#include <string>

using namespace batchtest;
static U loads, misses;
static bool Load(const char* key, Byte (&pixels)[256]) {
    std::printf("load(%s) ", key);
    ++loads;
    if (*key == '!') {
        ++misses;
        return false;
    }
    floats::Random rng{loads * 0x732110a7u};
    for (auto& b : pixels) b = Byte(rng.Next());
    return true;
}
static void Log(int category, const char* message) { std::printf("log%d(%s) ", category, message); }
