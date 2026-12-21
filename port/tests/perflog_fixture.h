#pragma once
#include "float_fixture.h"
#include <ctime>
#include <string>

namespace perf {
static unsigned iteration, calls;
static std::string filename, output;
static std::time_t Now() {
    // Both processes use their host CRT local time zone. Cover a change
    // between the file name timestamp and the report timestamp.
    const int start=iteration==1 ? 1609545590 : 1609459200 + int(iteration%12000)*7919;
    return std::time_t(start + (calls++ ? 65 : 0));
}
static void Start() {
    calls=0;
    filename.clear();
    output.clear();
}
static void Print(const char* s) { std::printf("[%s]\n",s); }
} // namespace perf
