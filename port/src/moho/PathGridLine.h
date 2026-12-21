#pragma once
#include "SimulationCoords.h"
#include <cstdlib>

namespace Moho {
// 0xb475e0, 0xb476b0. A zero-length segment is empty. Other segments
// include both endpoints. Equal deltas advance the Z coordinate first.
class GridLine {
    int x,z,stepX,stepZ,dx,dz,error;
    bool alongX;
    int count;
public:
    GridLine(SOCellPos a,SOCellPos b) : x(a.x),z(a.z),stepX(a.x>b.x ? -1:1),stepZ(a.z>b.z ? -1:1),
        dx(2*std::abs(int(b.x)-a.x)),dz(2*std::abs(int(b.z)-a.z)),
        error(dx>dz ? dz-dx/2:dx-dz/2),alongX(dx>dz),count((alongX ? dx:dz)/2) {
        if (count) ++count;
    }
    explicit operator bool() const { return count>0; }
    SOCellPos Point() const { return {std::int16_t(x),std::int16_t(z)}; }
    void Next() {
        if (alongX) {
            if (error>=0) { z+=stepZ; error-=dx; }
            x+=stepX;
            error+=dz;
        } else {
            if (error>=0) { x+=stepX; error-=dz; }
            z+=stepZ;
            error+=dx;
        }
        --count;
    }
};
} // namespace Moho
