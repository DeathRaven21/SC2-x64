#pragma once
#include "float_fixture.h"
#include <initializer_list>
#include <limits>

using U = std::uint32_t;
using Tick = std::int64_t;
constexpr auto Infinity = (std::numeric_limits<Tick>::max)();
constexpr Tick Epoch = 2440588LL * 86400000000LL;

static void CheckAt(bool condition, int line) {
    if (!condition) {
        std::fprintf(stderr, "timedmutex failure at line %d\n", line);
        std::abort();
    }
}
#define Check(test) CheckAt((test), __LINE__)

struct Schedule {
    unsigned created, closed, signaled, waits;
    bool pending, nested, raceCreation, nestedWait, releaseTwice;
    unsigned races;
    bool timeout, failed;
    Tick now;
};
static Schedule s;
static U Create();
static void Close(U id);
static void Signal(U id);
static bool Wait(U id, U ms);
