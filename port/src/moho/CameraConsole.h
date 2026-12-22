#pragma once
#include "Camera.h"
#include "CameraLua.h"
#include "ConsoleVariables.h"

namespace Moho::draw {

// 0x1064620, 0x1087a20 and 0x1087e20. These borrow global camera settings.
struct CameraCommands {
    explicit CameraCommands(Console& c)
        : mLOD(c,"cam_DefaultLOD","default value for camera level-of-detail scaling factor",Camera::defaultLOD),
          mFOV(c,"cam_FPSFOV","FOV to use for FPS camera mode, in degrees",Camera::fpsFov),
          mClip(c,"cam_MinNearClipNIS","Set the camera minimum near clip value for the NIS",CameraMinNearClipNIS) {}
private:
    TConVar<float> mLOD,mFOV,mClip;
};

} // namespace Moho::draw
