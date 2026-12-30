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
                         Moho::draw::Point2 size) {
        // Both new and restored PC sessions frame the playable area at
        // unit aspect before the map-specific zoom limit takes effect.
        const auto& bounds=map.PlayableArea();
        const float scale=Moho::CameraSettings{}.extraWidth;
        const float range=std::max(scale*(bounds.x1-bounds.x0)*scale,float(bounds.y1-bounds.y0));
        camera.singlePrecisionZoom=true;
        // The first clamp uses the unit-aspect viewport. A restricted
        // playable rectangle can move the initial focus before widening
        // the viewport makes additional panning possible.
        Moho::FocusWorldCamera(camera,map,{0,0},{1,1},nullptr,range);
        camera.ClampFocus();
        camera.SetViewport({0,0},size);
        // Apply the final pitch and collision height at the client aspect.
        camera.Advance(map,1.f,0.f);
        camera.RefreshView();
    }
    static void Open(lua_State* L,Moho::CameraImpl& camera,const Moho::STIMap& map,
                     Moho::draw::Point2 size,bool restored) {
        Overview(camera,map,size);
        // Load publishes the current rectangle and settings only. It
        // keeps the overview instead of asking for an avatar transition.
        if (restored) return;
        stockskirmish::Script(L,R"lua(
            for _,request in ipairs(playerSync.cameras or {}) do
                if request.Type=='CAMERA_DEFAULT_INIT' then
                    local camera=setmetatable({},{__index=_G})
                    doscript('/lua/user/usercamera.lua',camera)
                    -- The opening publication contains spawn transforms.
                    -- PC zooms to the first terrain-aligned avatar pose.
                    -- Resume on the next user frame, preserving the stock
                    -- script's zoom duration and selection delay.
                    ForkThread(function(start,req)
                        WaitFrames(1)
                        start(req)
                    end,camera.UserDefaultCameraInit,request)
                end
            end
        )lua");
    }
};

} // namespace stockplay
