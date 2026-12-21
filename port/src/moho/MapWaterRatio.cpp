#include "STIMap.h"
#include <limits>

namespace Moho {
float STIMap::WaterRatio() const {                                             // 0x704230
    const float surface=WaterElevation();
    float wet=0.f,total=0.f;
    // The original samples every eighth cell while skipping the perimeter.
    // Its integer bounds round partial blocks down before dropping the edge.
    const int nx=Width()/8-1,nz=Height()/8-1;
    for (int x=1;x<nx;++x)
        for (int z=1;z<nz;++z) {
            if (surface>TerrainSample(x*8,z*8)) wet+=1.f;
            total+=1.f;
        }
    // Keep DIVSS's negative indefinite for an empty grid. Constant folding
    // zero divided by zero can otherwise produce a positive quiet NaN.
    return total ? wet/total : -std::numeric_limits<float>::quiet_NaN();
}
} // namespace Moho
