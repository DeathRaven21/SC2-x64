#pragma once
#include "float_fixture.h"
using U = uint32_t;
static U events;
static void Event(U value) { events = events * 31 + value; }
static void PrintOutput(U cube, U face, U a, U b, U depth, U x, U y, U z) {
    std::printf("%u/%u/%u/%u/%u ",cube,face,a,b,depth);
    floats::Print(x); floats::Print(y); floats::Print(z);
}
struct Request {
    U mode, first, second, depth, face, x, y, z;
};
static U wanted, op;
static void CheckFactory(U slot, U received, U expected) {
    if (op != slot || received != expected) std::abort();
    Event(slot);
    Event(received);
}
