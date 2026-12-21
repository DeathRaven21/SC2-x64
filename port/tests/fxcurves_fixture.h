#pragma once
#include "cmdassistser_fixture.h"

namespace fxcurves {
using namespace cmdassistser;
inline U Count(U n) { return n%10; }
inline U Keys(U n) { return (n*13+n/5)%7; }
inline float Number(U n,U i) {
    return (n+i)%17 ? float(int(n*37+i*29)%2741-1370)*.03125f:-0.f;
}
inline void Emit(float v) { std::printf("%08x",floats::Bits(v)); }
} // namespace fxcurves
