#pragma once

namespace Moho {
struct SessionPhase {
    int phase=0;                                                               // 0x18ca630
    bool canRestart=false;                                                     // session +0x38 has restart data
    bool pendingExit=false;                                                    // 0x18ca5e6

    bool Loading() const { return phase==1 || phase==2; }                       // 0xa812c0
    bool Active() const { return phase!=0; }                                     // 0xa812f0
    bool Playing() const { return phase==11; }                                  // 0xa81300
    bool Stopping() const { return phase==12 || phase==13; }                    // 0xa81310
    void ResumePreparation() { if (phase==8) phase=7; }                          // 0xa81330

    void RequestExit() {                                                       // 0xa81350
        switch (phase) {
        case 0: break;
        case 2: case 3: case 4: case 7: case 8: case 9:
            pendingExit=true;
            break;
        default: phase=13; break;
        }
    }
    void RequestRestart() {                                                    // 0xa81390, 0xa3e2d0, 0xa8b41a
        if (phase!=0 && phase!=2 && canRestart) phase=12;
    }
};
} // namespace Moho
