#pragma once
#include "Camera.h"
#include "ConsoleVariables.h"

namespace Moho::draw {

// 0x1064620 and 0x1087a20. The two variables borrow global camera settings.
struct CameraCommands {
    explicit CameraCommands(Console& c)
        : mLOD(c,"cam_DefaultLOD","default value for camera level-of-detail scaling factor",Camera::defaultLOD),
          mFOV(c,"cam_FPSFOV","FOV to use for FPS camera mode, in degrees",Camera::fpsFov) {}
private:
    TConVar<float> mLOD,mFOV;
};

} // namespace Moho::draw
