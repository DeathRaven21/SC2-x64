#pragma once
#include <xmmintrin.h>

namespace gpg::gal {
#pragma clang fp contract(off)

// x86 D3DXMatrixInverse at import 0x10c5a78. Input and output must be
// distinct. Check the result before using the output on singular input.
// Cofactors ordered by column. For a given row i, XOR by 1,2,3
// visits the remaining rows in the permutation used by the SIMD path.
// Preserve the six products of each minor and their rounding order.
inline bool InvertMatrix(const float (&m)[4][4],float (&out)[4][4]) {
    for (unsigned i=0; i<4; ++i) {
        const auto& x=m[i^1];
        const auto& y=m[i^2];
        const auto& z=m[i^3];
        const float dc=x[3]*z[2], cd=x[2]*z[3];
        const float bc=x[1]*z[2], cb=x[2]*z[1];
        const float bd=x[1]*z[3], db=x[3]*z[1];
        const float ad=x[0]*z[3], da=x[3]*z[0];
        const float ab=x[0]*z[1], ba=x[1]*z[0];
        const float ac=x[0]*z[2], ca=x[2]*z[0];

        out[0][i]=y[1]*dc-y[1]*cd+y[3]*cb-y[3]*bc+y[2]*bd-y[2]*db;
        out[1][i]=y[0]*cd-y[0]*dc-y[2]*ad+y[2]*da+y[3]*ac-y[3]*ca;
        out[2][i]=y[3]*ba-(y[0]*bd-y[0]*db+y[3]*ab)+y[1]*ad-y[1]*da;
        out[3][i]=y[2]*ab-(y[0]*cb-y[0]*bc)-y[2]*ba-y[1]*ac+y[1]*ca;
    }
    const float det=(m[3][0]*out[0][3]+m[1][0]*out[0][1])+(m[2][0]*out[0][2]+m[0][0]*out[0][0]);
    if (det==0 || det!=det) return false;
    const float r=_mm_cvtss_f32(_mm_rcp_ss(_mm_set_ss(det)));
    const float scale=(r+r)-det*(r*r);
    for (auto& row:out) for (auto& x:row) x*=scale;
    return true;
}

} // namespace gpg::gal
