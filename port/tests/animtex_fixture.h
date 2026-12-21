#pragma once
#include "float_fixture.h"
#include <string>

static unsigned remaining, serial, live;
static void Check(bool ok) { if (!ok) std::abort(); }
static unsigned RecordLoad(const char* key, uint32_t options, bool fallback) {
    std::printf("L(%s,%u,%d)", key, options, fallback);
    if (++serial % 9 == 0) return 0;
    ++live;
    return serial;
}
static bool Exists(const char* key, bool flag) {
    std::printf("E(%s,%d)", key, flag);
    if (!remaining) return false;
    --remaining;
    return true;
}
