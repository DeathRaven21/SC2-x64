#pragma once

namespace Moho {
class CSimDriver;

struct UserFrameTiming {
    static inline float skewBase=1.03f;                                       // 0x15265e8
    static inline float skewMax=1.1f;                                         // 0x15265ec
    static inline bool runFree=false;                                         // 0x18ca636

    static float Rate(int speed,float skew);                                  // 0xa82a90
    static float Rate(const CSimDriver*);
    static float Delay(const CSimDriver*,bool held,bool complete,float fraction); // 0xa8cce0
};
} // namespace Moho
