#pragma once
#include "stock_skirmish_native.h"
#include "../src/moho/CameraStartup.h"
#include "../src/moho/STIMap.h"
#include <algorithm>

namespace stockplay {

struct SkirmishCamera {
    // The initial sync precedes WorldCamera registration. BindKeys has now
    // loaded the map's defaults and UserPanel has attached the army avatars.
    static void Overview(Moho::CameraImpl& camera,const Moho::STIMap& map,
                         Moho::draw::Point2 size,bool restored) {
        // A new PC session frames the playable area at unit aspect before
        // loading the map's zoom multiplier and real viewport. Restore
        // starts at the final maximum, with no avatar zoom of its own.
        const auto& bounds=map.PlayableArea();
        const float scale=Moho::CameraSettings{}.extraWidth;
        const float range=std::max(scale*(bounds.x1-bounds.x0)*scale,float(bounds.y1-bounds.y0));
        camera.singlePrecisionZoom=true;
        Moho::FocusWorldCamera(camera,map,{0,0},size,nullptr,restored?0.f:range);
        // Apply playable-area limits before presenting the overview. A save
        // can supply a rectangle and defaults without asking for a zoom.
        camera.Advance(map,1.f,0.f);
        camera.RefreshView();
    }
    static void Open(lua_State* L,Moho::CameraImpl& camera,const Moho::STIMap& map,
                     Moho::draw::Point2 size,bool restored) {
        Overview(camera,map,size,restored);
        stockskirmish::Script(L,R"lua(
            for _,request in ipairs(playerSync.cameras or {}) do
                if request.Type=='CAMERA_DEFAULT_INIT' then
                    local camera=setmetatable({},{__index=_G})
                    doscript('/lua/user/usercamera.lua',camera)
                    ForkThread(camera.UserDefaultCameraInit,request)
                end
            end
        )lua");
    }
};

} // namespace stockplay
