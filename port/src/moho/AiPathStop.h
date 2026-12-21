#pragma once
#include "AiPathSpline.h"

namespace Moho {
class Unit;

// 0x66e500. Types 3 and 4 are the two stop paths. The latter brakes
// twice as hard and keeps the spline alive for at least seven points.
void BuildStopPath(CAiPathSpline&,const Unit&,EPathType);
} // namespace Moho