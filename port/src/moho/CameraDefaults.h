#pragma once
#include "CameraImpl.h"

struct lua_State;
namespace Moho {
class CameraList;

// The game shares these defaults across the current player's cameras.
// InitialHeading applies only to the camera that requested the import.
struct CameraDefaults : CameraControls {
    CameraSettings settings;
    float shakeScale=1,entityBoxExpand=30;
    void Apply(CameraImpl&) const;
    bool Load(lua_State*,CameraImpl&,const char* module="/lua/system/CameraDefaults.lua",
              const char* table="CurrentCameraDefaults",const CameraList* views=nullptr); // 0x9bc250
    void ResetWorldCamera(lua_State*,const CameraList&,const STIMap&);          // 0x9c5810
};
} // namespace Moho