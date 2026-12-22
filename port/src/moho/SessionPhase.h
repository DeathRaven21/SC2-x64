#pragma once

namespace Moho {
struct SessionPhase {
    int phase=0;                                                               // 0x18ca630
    bool canRestart=false;                                                     // session +0x38 has restart data
    void RequestRestart() {                                                    // 0xa3e2d0, 0xa8b41a
        if (phase!=0 && phase!=2 && canRestart) phase=12;
    }
};
} // namespace Moho
