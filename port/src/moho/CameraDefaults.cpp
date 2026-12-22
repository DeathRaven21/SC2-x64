#include "CameraDefaults.h"
#include "CameraList.h"
#include "LuaUtility.h"
extern "C" {
#include <lua.h>
}

namespace Moho {

void CameraDefaults::Apply(CameraImpl& camera) const {
    camera.settings=settings;
    camera.settings.clampFactor=joyDetach;
    camera.controls=*this;
    camera.shake.scale=shakeScale;
    camera.tracking.entityBoxExpand=entityBoxExpand;
}

bool CameraDefaults::Load(lua_State* L,CameraImpl& camera,const char* module,const char* table,
                          const CameraList* views) {
    const auto root=LuaImport(L,module);
    struct Restore {
        lua_State* state;
        int top;
        ~Restore() { lua_settop(state,top); }
    } restore{L,lua_gettop(L)};
    if (!root.Push() || !lua_istable(L,-1)) return false;
    lua_pushstring(L,table);
    lua_rawget(L,-2);
    if (!lua_istable(L,-1)) return false;

    auto read=[&](const char* name,auto& target,bool asFlag=false) {
        lua_pushstring(L,name);
        lua_rawget(L,-2);
        const bool found=!lua_isnil(L,-1);
        if (found) {
            if (asFlag) target=lua_toboolean(L,-1)!=0;
            else target=float(lua_tonumber(L,-1));
        }
        lua_pop(L,1);
        return found;
    };
    read("NearZoom",settings.nearZoom);
    read("FarZoom",settings.farZoom);
    read("NearFOV",settings.nearFov);
    read("FarFOV",settings.farFov);
    read("NearPitch",settings.nearPitch);
    read("FarPitch",settings.farPitch);
    read("ZoomAmount",settings.zoomAmount);
    read("ZoomSpeedSmall",settings.minimumRate);
    read("ZoomSpeedLarge",settings.zoomRate);
    read("SpinSpeed",settings.spinSpeed);
    read("PanSpeed",panSpeed);
    read("KeyPanSpeed",keyPanSpeed);
    read("JoyPanSpeed",joyPanSpeed);
    read("MinSpinPitch",settings.minPitch);
    read("MaxZoomMult",settings.extraWidth);
    read("SpinWithPitch",settings.spinPitch,true);
    if (read("InitialHeading",camera.targetYaw)) camera.yaw=camera.targetYaw;
    read("ZoomToCursor",settings.zoomToCursor,true);
    read("FixedDistToCollisionMesh",fixedDistance,true);
    // The first five controller values go through LuaPlus' boolean
    // conversion, then cvtsi2ss, even though their storage is float.
    read("JoyCameraZoomSpeed",joyZoomSpeed,true);
    read("JoyCameraNearPanRate",joyNearPan,true);
    read("JoyCameraMidPanRate",joyMidPan,true);
    read("JoyCameraFarPanRate",joyFarPan,true);
    if (read("JoyReticleDetatchDistance",joyDetach,true)) settings.clampFactor=joyDetach;
    read("JoyPanAccelerateMultiplier",joyAcceleration);
    read("JoyCameraNearZoom",settings.controllerNearZoom);
    if (views)
        for (auto* view:views->Cameras()) Apply(*view);
    Apply(camera);
    return true;
}

void CameraList::ResetWorld(const STIMap& map) {
    for (const auto& entry:entries) entry.camera->ResetWorld(map);
}

void CameraDefaults::ResetWorldCamera(lua_State* L,const CameraList& cameras,const STIMap& map) {
    if (auto* world=cameras.Find("WorldCamera")) {
        world->ResetWorld(map);
        Load(L,*world,"/lua/system/CameraDefaults.lua","CurrentCameraDefaults",&cameras);
    }
}

} // namespace Moho