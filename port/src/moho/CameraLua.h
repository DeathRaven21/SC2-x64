#pragma once
struct lua_State;
namespace Moho {
class CameraList;
class CameraImpl;

CameraImpl& RequireCamera(lua_State*,int index=1);                             // 0x9c88f0
// The registry and cameras are borrowed. The host removes them before the
// script state closes. A lookup returns the original script object table.
void RegisterCameraLookup(lua_State*,CameraList&);                             // 0x9c16d0
} // namespace Moho
