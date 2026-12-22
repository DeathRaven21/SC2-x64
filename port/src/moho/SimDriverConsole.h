#pragma once
#include "ConsoleVariables.h"

namespace Moho {
struct SimDriverConsole {
    inline static bool Interlocked=true;                                      // 0x1526a1e
    inline static int IssueThreadDebugLevel=0;                                // 0x18ca520
    inline static float Lag=500.f;                                            // 0x1526cbc
    inline static int DebugDelay=0;                                           // 0x18ca524

    explicit SimDriverConsole(Console& console)
        : mInterlocked(console,"sim_Interlocked",
              "If true, force the sim and UI threads to run interlocked.",Interlocked), // 0x107f960
          mDebug(console,"sim_IssueThreadDebugLevel",
              "How much debug spam to spew from the issue thread.",IssueThreadDebugLevel), // 0x107f9a0
          mLag(console,"net_Lag","Lag, in milliseconds.",Lag),                 // 0x107f9e0
          mDelay(console,"sim_DebugDelay",
              "Milliseconds to delay each sim tick to simulate a slow sim.",DebugDelay) {} // 0x107fa20
private:
    TConVar<bool> mInterlocked;
    TConVar<int> mDebug;
    TConVar<float> mLag;
    TConVar<int> mDelay;
};
} // namespace Moho
