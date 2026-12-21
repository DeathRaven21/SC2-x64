#pragma once

namespace Moho::StrategicSettings {
inline int stretchCursorClumpRange=50;                       // 0x151df20
inline float zoomLowerBound=125.f;                           // 0x151de3c
inline bool viewClumping=true;                               // 0x151de61
inline float selectedAlpha=1.f;                              // 0x151debc
inline float unselectedAlpha=.7f;                            // 0x151dec0
inline bool alwaysVisible=true;                              // 0x151de62
inline int minUnits=2;                                       // 0x151dec4
inline bool scaleToNumUnits=true;                            // 0x151de63
inline float scaleSmall=.85f;                                // 0x151dec8
inline float scaleLarge=1.25f;                               // 0x151decc
inline int smallUnits=5;                                     // 0x151ded0
inline int largeUnits=20;                                    // 0x151ded4
inline bool freezeOnHover=false;                             // 0x18cad3f
} // namespace Moho::StrategicSettings
