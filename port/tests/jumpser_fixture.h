#pragma once
#include "cmdmoveser_fixture.h"
#include <cstring>

namespace jumpser {
using namespace cmdmoveser;
inline U Count(U n) { return n%13; }
inline int Version(U n) { return n%4 ? int((n/4)%4)-1:1; }
inline U Caps(U n) { return 0x80000001u ^ (n*0x6712a359u); }
inline std::string Name(U n,U i) {
    switch ((n+i)%6) {
    case 0: return {};
    case 1: return std::string("a\0jump",6);
    case 2: return std::string(15,'a');
    case 3: return std::string(16,'b');
    default: return "ability-with-long-name-"+std::to_string(i+100*n);
    }
}
inline bool Enabled(U n,U i) { return (n^i)&1; }
} // namespace jumpser
