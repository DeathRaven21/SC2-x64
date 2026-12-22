#pragma once
#include "PathSearch.h"
#include "StrategicSettings.h"
#include "UserWorldInput.h"
#include "WorldViewSettings.h"
#include "DrawMath.h"
#include <cmath>
#include <cstring>

namespace Moho {
// One controller per world view. The pointer, pause and selection state is
// shared with the normal mouse/keyboard and button dispatch paths.
struct WorldViewPad {
    WorldViewPad(WorldStickState& axes,WorldController& pad,bool& pending)
        : stick(axes),controller(pad),resetPending(pending) {}
    WorldStickState& stick;
    WorldController& controller;
    bool& resetPending;                                                        // +0x866
    bool cursorBlocked=false;                                                  // 0x18f3b25
    bool allowFocusChange=false;                                               // session +0x4c8
    bool disabled=false;                                                       // +0x8b5
    bool stickZoom=false;                                                      // +0x8bc
    float stickyScale=1;                                                       // +0x8b8
    int zoomState=0;                                                           // +0x918
    static inline int held=0;                                                  // 0x18f499c
    enum Timer : unsigned { CameraReset,Trigger,Accept,Context };               // 0xc1e330
    std::function<void(Timer,int milliseconds)> restart;

    template<class Camera>
    static void ToggleTracking(Camera& camera,SimConsoleContext& view) {         // 0xc27060
        auto& selected=view.selected;
        auto first=selected.begin();
        while (first!=selected.end() && !first->second.Get()) first=selected.erase(first);
        if (first==selected.end()) return;
        if (camera.TrackedEntity()==first->second.Get()) camera.StopTracking();
        else {
            UserSelection live;
            for (const auto& item:selected)
                if (auto* entity=item.second.Get()) live.try_emplace(entity,entity);
            camera.FocusSelection(live,true,camera.Distance(),0);
        }
    }

    template<class Camera>
    void Pan(Camera& camera,float elapsed) {                                    // 0xc27110
        if (!stick.leftX && !stick.leftY) return;
        if (controller.BlocksCancel() || allowFocusChange || disabled) {
            stick.leftX=stick.leftY=0;
            return;
        }
        SCoordsVec2 axis{float(-stick.leftX),float(stick.leftY)};
        NormalizePathDirection(axis);
        camera.Scroll({axis.x*elapsed,axis.z*elapsed},false);
    }

    template<class Camera>
    void Rotate(Camera& camera,float elapsed) {                                 // 0xc271f0
        const float distance=camera.Distance();
        if (distance<StrategicSettings::zoomLowerBound && !cursorBlocked) {
            if ((stick.turnX || stick.turnY) && restart) restart(CameraReset,500);
            if (!stick.turnX && !stick.turnY) return;
            if (controller.BlocksCancel()) {
                stick.turnX=stick.turnY=stick.rightY=0;
                return;
            }
            float rate=WorldViewSettings::cameraRotateRate;
            camera.Orbit(-(float(stick.turnX)*rate*elapsed),
                         float(stick.turnY)*rate*elapsed*(WorldViewSettings::invertRightYAxis?-1.f:1.f));
            resetPending=true;
        } else if (distance>=StrategicSettings::zoomLowerBound && resetPending) {
            camera.Reset();
            resetPending=false;
        }
    }

    template<class Camera>
    void Timeout(Camera& camera,unsigned id) {                                  // 0xc27340
        switch (id) {
        case CameraReset:
            if (WorldViewSettings::enableCameraSnapBack && resetPending) {
                camera.Reset();
                resetPending=false;
            }
            break;
        case Trigger:
            if (stick.rightTrigger && stick.armed) stick.armed=false;
            break;
        case Accept:held=1;break;
        case Context:held=2;break;
        }
    }

    template<class Camera>
    bool Snap(Camera& camera,std::int16_t raw) {                                // 0xc273d0
        const int magnitude=std::abs(int(raw));
        const float map=camera.MapDistance();
        if (zoomState==1) {
            if (!magnitude || magnitude>=10000) {
                zoomState=0;
                camera.SetZoomScale(1);
                return false;
            }
            const float distance=WorldViewSettings::stickZoomSet*map;
            (void)camera.Distance();
            camera.SetTargetDistance(distance);
            camera.SetZoomScale(stickyScale);
            return true;
        }
        if (zoomState!=0) return false;
        const float distance=camera.Distance();
        // The entry comparison uses signed DI. At -32768 its absolute
        // value wraps back to -32768. The exit test above is unsigned.
        if (std::int16_t(magnitude)<10000 &&
            distance>=WorldViewSettings::stickZoomMin*map &&
            distance<WorldViewSettings::stickZoomMax*map) {
            camera.SetTargetDistance(WorldViewSettings::stickZoomSet*map);
            camera.SetZoomScale(stickyScale);
            zoomState=1;
            return true;
        }
        return false;
    }

    template<class Camera>
    void Zoom(Camera& camera,float elapsed,lua_State* L) {                       // 0xc27530
        if (stick.zoom) {
            if (restart) restart(CameraReset,500);
            float steps=float(stick.zoom)*WorldViewSettings::cameraZoomRate*elapsed;
            if (WorldViewSettings::invertRightYAxis) steps=-steps;
            if (controller.BlocksCancel()) stick.zoom=stick.rightY=0;
            else if (steps>0 || steps<0) {
                if (steps>0) {
                    draw::Point2 origin,size;
                    camera.GetViewport(origin,size);
                    camera.SetPointer(size.x*.5f+origin.x,size.y*.5f+origin.y);
                }
                if (!stickZoom || !Snap(camera,stick.zoom)) Slider(L,steps);
            }
        }
        if (!std::strcmp(camera.Name(),"WorldCamera")) DeadZone(L);
    }
private:
    void Slider(lua_State*,float) const;                                        // 0xc2b350
    void DeadZone(lua_State*) const;
};
} // namespace Moho
