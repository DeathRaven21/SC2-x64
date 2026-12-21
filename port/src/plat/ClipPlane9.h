#pragma once
#include <d3dx9math.h>
#include "gpg/MatrixInverse.h"

// The x86 D3DX9 DLL rounds the plane dot product through x87 and uses
// SSE reciprocal estimates for the other two operations. Calling its x64
// counterpart changes even ordinary finite planes by several ULPs.
namespace gpg::gal::clip9 {
#pragma clang fp contract(off)

inline D3DXPLANE Plane(const D3DXVECTOR3& p,const D3DXVECTOR3& n) {
    const float d=-float(double(p.x)*n.x+double(p.y)*n.y+double(p.z)*n.z);
    const float len=n.x*n.x+n.y*n.y+n.z*n.z;
    if (!(len >= 0x1p-46f)) return {0,0,0,0};
    const float r=_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(len)));
    const float scale=(3.0f-(r*len)*r)*(0.5f*r);
    return {n.x*scale,n.y*scale,n.z*scale,d*scale};
}

inline bool Inverse(const D3DXMATRIX& m,D3DXMATRIX& out) {
    return InvertMatrix(m.m,out.m);
}

inline D3DXPLANE Transform(const D3DXPLANE& p,const D3DXMATRIX& m) {
    D3DXMATRIX inv;
    if (!Inverse(m,inv)) return {0,0,0,0};
    // A plane transforms by the inverse transpose. Pair the high and low
    // halves of the four-term dot product before the final addition.
    auto dot=[&](const float* r) { return (p.d*r[3]+p.c*r[2])+(p.b*r[1]+p.a*r[0]); };
    return {dot(inv.m[0]),dot(inv.m[1]),dot(inv.m[2]),dot(inv.m[3])};
}

} // namespace gpg::gal::clip9
