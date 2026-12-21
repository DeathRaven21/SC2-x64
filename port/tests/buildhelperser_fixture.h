#pragma once
#include "cmdmoveser_fixture.h"
#include <string>
namespace buildhelperser {
using namespace cmdmoveser;
inline std::string Mode(U n) {
    switch (n%5) {
    case 0: return {};
    case 1: return std::string("mode\0name",9);
    case 2: return std::string(15,'A');
    case 3: return std::string(16,'B');
    default: return "A longer build mode "+std::to_string(n);
    }
}
inline U Increment(U n) { return n%17?floats::Bits(Radius(n)):0x7fc12345u; }
} // namespace buildhelperser
