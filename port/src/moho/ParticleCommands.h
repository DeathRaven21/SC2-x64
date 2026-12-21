#pragma once
#include "ConsoleVariables.h"

namespace Moho {

struct ParticleCommands {
    static inline bool beams=true;                                              // 0x1527771
    static inline float waterSurface=-101.f;                                    // 0x152777c

    explicit ParticleCommands(Console& c)
        : mBeams(c,"ren_Beams","Render the beam fx.",beams),                     // 0x10653d0
          mWater(c,"efx_ParticleWaterSurface",
                 "Sort order at which particles start rendering under water",waterSurface) {} // 0x1065410
private:
    TConVar<bool> mBeams;
    TConVar<float> mWater;
};

} // namespace Moho
