#pragma once
#include "ConsoleVariables.h"

namespace Moho {
// The setting is shared by all managers. Keep the spelling from the executable.
struct ClientConsole {
    inline static float ReceivedBeatDelay=50.0f;                              // 0x152770c
    explicit ClientConsole(Console& console)
        : mDelay(console,"client_ReceivedBeatDelay",
                 "How many millisends to wait before sending RECEIVED_BEAT after getting a CMD_ADVANCE.",
                 ReceivedBeatDelay) {}                                        // 0x106a700
private:
    TConVar<float> mDelay;                                                    // 0x10a1d20
};
} // namespace Moho
