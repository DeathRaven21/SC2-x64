#pragma once
#include "gpg/Geometry.h"

namespace Moho::draw {
struct EconomyOverlaySettings {
    static inline bool hide=true;                                              // 0x15266df
    static inline bool floating=false;                                         // 0x18ca5d4
    static inline int point=20;                                                // 0x1526754
    static inline float duration=4;                                            // 0x1526758
    static inline float velocity=-50;                                          // 0x152675c
    static inline gpg::Vector3 mass{-1,1,0};                                   // 0x1526760, 64, 0x18ca5d8
    static inline gpg::Vector3 energy{1,4,0};                                  // 0x1526768, 6c, 0x18ca5dc
};
} // namespace Moho::draw
