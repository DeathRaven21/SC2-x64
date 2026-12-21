#pragma once
#include <cmath>

namespace gpg {
// FLD/FSTP quiets a signaling NaN. A plain copy does not.
inline float LoadX87(float v) {
    return std::isnan(v) ? v+v : v;
}

// ADDSS keeps the first operand's NaN when both are NaNs. Compilers
// can exchange the operands of plain addition, changing the result's sign.
inline float AddOrdered(float a,float b) {
    return std::isnan(a) ? LoadX87(a):a+b;
}
} // namespace gpg
