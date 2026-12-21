#pragma once
#include "CameraImpl.h"

struct lua_State;
namespace Moho {
class CameraList;

// The game shares these defaults across the current player's cameras.
// InitialHeading applies only to the camera that requested the import.
struct CameraDefaults {
    CameraSettings settings;
    float panSpeed=1,keyPanSpeed=1,joyPanSpeed=1;
    bool fixedDistance=true;
    float joyZoomSpeed=1,joyNearPan=600,joyMidPan=480,joyFarPan=360;
    float joyDetach=3,joyAcceleration=4;

    bool Load(lua_State*,CameraImpl&,const char* module="/lua/system/CameraDefaults.lua",
              const char* table="CurrentCameraDefaults",const CameraList* views=nullptr); // 0x9bc250
    void ResetWorldCamera(lua_State*,const CameraList&,const STIMap&);          // 0x9c5810
};
} // namespace Moho