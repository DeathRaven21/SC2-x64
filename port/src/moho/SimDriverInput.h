#pragma once
#include "BVIntSet.h"
#include "Camera.h"
#include <vector>

namespace Moho {
class CSimDriver;
class Sim;

// The driver copies this state under its command lock. The worker then
// hands the independent copy to the simulation to prepare a frame.
struct InputSnapshot {
    int mFocusArmy=-1;                                                        // +0
    std::vector<draw::Camera> mCameras;                                        // +4
    bool mFlag14=false;                                                        // +0x14
    BVIntSet mSelection;                                                       // +0x20

    void Capture(const CSimDriver&);                                           // 0x86c3de
    void Apply(Sim&) const;                                                    // 0x87a43b
};
} // namespace Moho
