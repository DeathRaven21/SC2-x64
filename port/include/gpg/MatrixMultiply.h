#pragma once
#include "Geometry.h"
#include <cmath>

namespace gpg::gal {

// The x86 D3DXMatrixMultiply at import 0x10c5a64 sums the outer rows
// in pairs and the inner rows from left to right. The native library uses
// a different order. Keep all four products at single precision.
inline Matrix4 MultiplyMatrices(const Matrix4& a,const Matrix4& b) {
    Matrix4 out;
    for (unsigned row=0;row<4;++row) {
        for (unsigned column=0;column<4;++column) {
            float p0=a.row[row][0]*b.row[0][column];
            float p1=a.row[row][1]*b.row[1][column];
            float p2=a.row[row][2]*b.row[2][column];
            float p3=a.row[row][3]*b.row[3][column];
            float value=(row==0 || row==3) ? (p0+p1)+(p2+p3) : ((p0+p1)+p2)+p3;
            // For degenerate projections preserve the destination NaN of
            // the ordered SSE operations. Frustum masks depend on its sign.
            // In the fourth row D3DX uses B as the MULPS destination.
            if (std::isnan(value)) {
                auto product=[&](int k) {
                    float x=a.row[row][k],y=b.row[k][column];
                    float first=row==3 ? y : x;
                    return std::isnan(first) ? first+first : x*y;
                };
                auto add=[](float x,float y) { return std::isnan(x) ? x : x+y; };
                float pair=add(product(0),product(1));
                value=(row==0 || row==3) ? add(pair,add(product(2),product(3)))
                                         : add(add(pair,product(2)),product(3));
            }
            out.row[row][column]=value;
        }
    }
    return out;
}

} // namespace gpg::gal
