#pragma once
#include "CameraDragger.h"
#include "IndicatorConsole.h"
#include "MauiControl.h"
#include "MauiKeyCode.h"
#include "WorldViewFocus.h"
#include "WorldViewPad.h"

namespace Moho {
struct WorldViewFrame {
    WorldViewFrame(WorldPointer& p,WorldMouseState& m,WorldViewPad& axes)
        : pointer(p),mouse(m),pad(axes) {}
    WorldPointer& pointer;
    WorldMouseState& mouse;
    WorldViewPad& pad;
    WorldViewFocus focus;
    const MauiKeyInput* keys=nullptr;
    bool controller=false,primary=false,secondary=false;
    bool keyboard=false;                                                       // +0x914
    bool blockPan=false;                                                       // 0x18f3d14
    bool iconsVisible=false;                                                   // +0x8b7
    draw::Point2 direction{};                                                 // +0x87c,+0x880

    // The host maps a scene hover to its parent panel and supplies the
    // active edge-scroll rectangle in desktop coordinates (exclusive end).
    std::function<bool()> worldFocused;
    std::function<void()> refreshHover,updateCursor;
    std::function<bool(gpg::Rect2i&)> scrollBounds;

    // The standalone PC view shares the keyboard and edge input stage.
    // It has no Maui viewport to receive the later frame notifications.
    template<class Camera>
    float AdvanceKeyboard(Camera& camera,float elapsed) {
        float pan=WorldViewSettings::keyboardPanSpeed;
        float rotation=WorldViewSettings::keyboardRotateSpeed;
        if (Down(MKEY_CONTROL)) {
            pan*=WorldViewSettings::keyboardPanMultiplier;
            rotation*=WorldViewSettings::keyboardRotateMultiplier;
        }
        if (!Down(MKEY_SPACE)) {
            if (mouse.turning && !draw::defaultIndicators.freeCamera && WorldViewSettings::autoResetPivot)
                camera.Reset();
            mouse.turning=false;
        }
        if (keyboard && !Down(MKEY_MENU) && !secondary) {
            if (Down(MKEY_INSERT)) {
                if (mouse.alternate) camera.Adjust(rotation*(Down(MKEY_SHIFT)?.05f:.25f));
                else camera.Orbit(rotation,0);
            } else if (Down(MKEY_DELETE)) {
                if (mouse.alternate) camera.Adjust(rotation*(Down(MKEY_SHIFT)?-.05f:-.25f));
                else camera.Orbit(-rotation,0);
            }
        }

        constexpr float limit=66.66666412353516f;
        const float frame=elapsed<limit?elapsed:limit;
        if (keyboard && !blockPan) {
            auto delta=ScrollDirection();
            // 0x6ec1e0 compares both float words, including negative zero.
            constexpr draw::Point2 zero{};
            if (!Down(MKEY_MENU) && std::memcmp(&delta,&zero,sizeof delta)) {
                if (mouse.alternate) {
                    float scale=Down(MKEY_SHIFT)?.05f:.5f;
                    delta.x*=scale;delta.y*=scale;
                    camera.Translate(delta.x,delta.y);
                } else {
                    SCoordsVec2 axis{delta.x,delta.y};
                    NormalizePathDirection(axis);
                    float speed=frame*pan;
                    camera.Scroll({speed*axis.x,speed*axis.z},true);
                }
            }
            if (mouse.alternate) {
                if (Down(MKEY_HOME)) direction=delta;
                else if (Down(MKEY_END)) direction={};
            }
        }
        return frame;
    }

    template<class Camera>
    void AdvanceControls(Camera& camera,float elapsed,lua_State* L) {
        const float frame=AdvanceKeyboard(camera,elapsed);
        if (controller) {
            pad.Pan(camera,frame);
            pad.Rotate(camera,frame);
            pad.Zoom(camera,frame,L);
        }
    }

    template<class Camera>
    void Advance(CMauiControl& control,Camera& camera,float elapsed) {            // 0xc27940
        auto* L=control.Table().State();
        pointer.Update();
        if (mouse.inside && !pointer.active && !pad.cursorBlocked) {
            if (updateCursor) updateCursor();
            std::vector<LuaObject> result;
            control.Call("OnUpdateCursor",result);
        }
        if (!controller && primary) {
            if (focus.refresh) {
                if (refreshHover) refreshHover();
                focus.refresh=false;
            }
            if (worldFocused && !worldFocused()) focus.Lose(L,pointer);
            else focus.Gain(L,controller);
        }

        AdvanceControls(camera,elapsed,L);
        const bool visible=!mouse.turning && !draw::defaultIndicators.freeCamera;
        if (visible!=iconsVisible) {
            iconsVisible=visible;
            NotifyIcons(control);
        }
        control.CMauiControl::OnFrame(elapsed);
    }
private:
    bool Down(EMauiKeyCode code) const { return keys && keys->IsKeyDown(code); }
    draw::Point2 ScrollDirection() const;
    void NotifyIcons(CMauiControl&) const;
};
} // namespace Moho
