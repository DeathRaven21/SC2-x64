#pragma once
#include "DrawBox.h"

namespace Moho::draw {
inline float SelectTolerance=4.f;                                              // 0x151de20

// The world's cursor query tests an infinite line. The selection frustum
// already limits the candidates to the camera's depth interval.
bool IntersectsLine(const Ray&,const Box3f&);                                  // 0xdabd00
} // namespace Moho::draw
