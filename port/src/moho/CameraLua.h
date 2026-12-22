#pragma once
#include "UserCommand.h"
struct lua_State;
namespace Moho {
class CameraList;
class CameraImpl;
class LuaFactory;

CameraImpl& RequireCamera(lua_State*,int index=1);                             // 0x9c88f0
// The registry and cameras are borrowed. The host removes them before the
// script state closes. A lookup returns the original script object table.
void RegisterCameraLookup(lua_State*,CameraList&);                             // 0x9c16d0
LuaFactory& CameraLuaFactory();                                                // 0x9c6700
// The optional session map is borrowed for the life of the Lua callbacks.
void RegisterCameraMethods(lua_State*,CameraList&,UserEntityMap* entities=nullptr);
void RegisterCameraSimQueries(lua_State*,CameraList&);
// Shared by the console, cutscene scripts and camera projection.
extern float CameraMinNearClipNIS;                                             // 0x1526a40
} // namespace Moho
