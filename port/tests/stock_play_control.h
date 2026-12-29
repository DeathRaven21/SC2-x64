#pragma once
#include "stock_play_window.h"
#include "stock_frame_view.h"
#include "../src/moho/CameraList.h"
#include "../src/moho/CameraLua.h"
#include "../src/moho/MauiControl.h"
#include "../src/moho/MauiFrameInput.h"
#include "../src/moho/WorldViewFrame.h"
#include "../src/moho/UIWorldView.h"
#include <functional>

namespace stockplay {
// The renderer and the headless PC check share the same input paths.
template<class Host,class View>
struct PlayerControls {
    Host& host;
    stockworld::Session& s;
    View& v;
    std::array<bool,256> keys{};
    bool middle=false,paused=false,worldSuspended=false;
    // Closing a menu doesn't send a map motion. Keep the last world point
    // until the mouse moves or another world event supplies a new point.
    bool panelPointer=false;
    int x=int(width)/2,y=int(height)/2;
    std::function<bool(Window::Input)> intercept{};
    WorldPointer pointer{};
    bool resetPad=false;
    WorldViewPad axes{s.input.stick,s.input.pad,resetPad};
    WorldViewFrame frame{pointer,s.input.mouse,axes};

    void BindCamera() {
        auto& cameras=CameraList::Get();
        RegisterCameraMethods(s.L,cameras,&s.orders.entities);
        v.controller.tracking.name="WorldCamera";
        // The view owns a concrete camera, bypassing CameraList::Create.
        v.controller.SetStickStrength(1.f);
        v.controller.Initialize(CameraLuaFactory().Get(s.L));
        cameras.Add(v.controller);
    }
    // Only the rendered view needs to remember whether its next Focus
    // should preserve defaults. Input-only callers have no such field.
    bool BindKeys() {
        auto handle=reinterpret_cast<MauiKeyInput::Handle>(host.window);
        auto& input=s.keyboard;
        input.windows={{handle,handle}};
        input.foreground=handle;
        input.keyState=[this](int key) -> std::int16_t {
            return unsigned(key)<keys.size() && keys[key]?-32768:0;
        };
        input.Bind(s.L);
        const bool loadCamera=!s.frameServices.cameras;
        if (loadCamera) {
            BindCamera();
            Require(CameraList::Get().Defaults().Load(s.L,v.controller),"World camera defaults");
        }
        // This view owns the world input directly. Use the same two script
        // tables as the primary Maui viewport, including pivot and zoom.
        Require(CUIWorldView::LoadInputSettings(s.L,s.input),"World view settings");
        CUIWorldView::ApplyInputSettings(s.input);
        frame.keyboard=true;
        frame.keys=&input;
        pointer.read=[this] { return WorldPointer::Point{x,y}; };
        frame.scrollBounds=[this](gpg::Rect2i& rect) {
            if (s.services.controller || !s.input.mouse.inside || s.input.mouse.captured || middle ||
                !s.keyboard.IsForeground()) return false;
            rect={0,0,int(width),int(height)};
            return true;
        };
        auto& map=UIKeyMap::Get();
        map.Clear();
        Require(map.Initialize(s.L) && map.Parse("Shift-A")==0x80000041 &&
                map.Parse("Ctrl-X")==0x40000058 && map.Parse("Alt-Comma")==0x200000bc,
                "stock keyboard layout");
        return loadCamera;
    }
    ~PlayerControls() {
        s.keyboard.keyState={};
        CameraList::Get().Remove(v.controller);
        UIKeyMap::Get().Clear();
    }

    std::function<UserUnit*()> commanderForHome{};
    void Home() {
        auto* commander=commanderForHome?commanderForHome():s.receiver.FindUnit({0});
        if (!commander) return;
        auto p=commander->mPosition;
        v.Focus(p.x,p.z,55);
    }
    // The pad samples the viewport center in UserWorldInput::UpdateCursor.
    // A mouse left over the PC HUD must not block that world sample.
    bool WorldHover(bool over,bool modal) const {
        if (modal) return false;
        if (!s.services.controller) return !over && !panelPointer;
        return !worldSuspended && !axes.cursorBlocked && !middle && !s.input.mouse.captured &&
               s.cursorState.padFocus && s.keyboard.IsForeground();
    }
    bool HasCursor(bool worldHover) const {
        return worldHover && (s.services.controller || s.input.mouse.inside);
    }
    void SampleCursor(bool worldHover) {
        if (HasCursor(worldHover) && !s.input.mouse.captured)
            s.input.UpdateCursor(s.cursorState,{float(x),float(y)});
    }
    void Scroll(float dt) {
        if (worldSuspended) return;
        if (frame.controller && !s.services.controller) v.controller.SetStickStrength(1.f);
        frame.controller=s.services.controller;
        v.controller.controller=frame.controller;
        CUIWorldView::ApplyInputSettings(s.input);
        frame.AdvanceControls(v.controller,dt,s.L);
    }
    void Shift(bool down) {
        keys[VK_SHIFT]=down;
    }
    void CancelDrag() {
        s.input.CancelSelection();
        s.input.CancelBuild();
        s.input.CancelEdit();
        s.input.context={};
        s.services.ResetFormation();
        middle=false;
    }
    // A mission can take focus between a press and its release. End the
    // old gestures once without sending an artificial click to the world.
    void SuspendWorld(bool value) {
        if (worldSuspended==value) return;
        worldSuspended=value;
        if (!value) return;
        CancelDrag();
        if (s.input.areaSelection) s.input.CancelArea();
        keys.fill(false);
        auto& mouse=s.input.mouse;
        mouse.space=false;
        if (mouse.captured || mouse.turning) {
            bool inside=mouse.inside;
            Pointer(MET_MouseExit,0,0,0);
            mouse.inside=inside;
        }
        mouse.deltaX=mouse.deltaY=0;
        if (intercept) intercept({WM_CANCELMODE,0,0});
    }
    void PanelPointer(Window::Input m) {
        // Dialogues and the world view share the same pointer position.
        switch (m.type) {
        case WM_MOUSEMOVE:
        case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: case WM_LBUTTONUP:
        case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK: case WM_RBUTTONUP:
        case WM_MBUTTONDOWN: case WM_MBUTTONDBLCLK: case WM_MBUTTONUP:
            x=short(LOWORD(m.point));y=short(HIWORD(m.point));
            s.input.mouse.inside=true;
            break;
        }
    }
    void Stop() {
        CancelDrag();
        EndUserCommandMode(s.L);
        auto selected=s.orders.Selected();
        s.orders.Issue(selected,SUnitCommand(UNITCOMMAND_Stop),true,false);
    }
    bool UsesEscapeBinding() const {
        return intercept && !s.launch.replay && !worldSuspended && !s.sim.mStopped;
    }
    void Key(WPARAM key,bool down,unsigned flags) {
        if (key>=keys.size()) return;
        bool repeat=down && keys[key];
        keys[key]=down;
        if (key==VK_SPACE) {
            s.input.mouse.space=down;
            if (!down) Pointer(MET_MouseMotion,0,0,0);
        }
        if (!down) return;
        if (repeat) flags|=1u<<30;
        // Windows sends WM_CHAR for only a subset of these keys. Translate
        // once from the original virtual key, preserving the repeat flag.
        MauiKeyEvent event{MET_Char,KeycodeMSWToMaui(int(key)),int(key),
                           keys[VK_SHIFT],keys[VK_CONTROL],keys[VK_MENU]};
        auto& bindings=UIKeyMap::Get();
        // Home centers the camera only while this chord has no stock or user binding.
        if (key==VK_HOME && !bindings.HasAction(event)) {
            if (!(flags&(1u<<30)) && !MAUI_KeyboardFocus() && !MAUI_SceneKeyboardFocus()) Home();
            return;
        }
        if (key==VK_ESCAPE) {
            if (s.input.SelectionDrag() || s.input.BuildDrag() || s.input.EditDrag() || middle) {
                if (!repeat) CancelDrag();
                return;
            }
            if (!UsesEscapeBinding()) {
                if (repeat) return;
                if (!GetUserCommandMode(s.L).name.empty()) EndUserCommandMode(s.L);
                else host.quit=true;
                return;
            }
        }
        if (s.sim.mStopped || key==VK_SHIFT || key==VK_CONTROL || key==VK_MENU) return;
        bindings.HandleKey(event,flags);
    }
    void Pointer(EMauiEventType type,int key,unsigned state,int wheel) {
        auto& e=s.event;
        e.type=type;
        e.keyCode=key;
        e.x=float(x);e.y=float(y);
        // Mouse messages carry Shift and Ctrl. Alt comes from the key
        // messages queued for this window before the button press.
        MauiMouseEvent buttons{};
        buttons.left=bool(state&MK_LBUTTON);
        buttons.middle=bool(state&MK_MBUTTON);
        buttons.right=bool(state&MK_RBUTTON);
        buttons.control=bool(state&MK_CONTROL);
        buttons.shift=bool(state&MK_SHIFT);
        buttons.alt=keys[VK_MENU];
        e.modifiers=buttons.Modifiers();
        e.wheelRotation=wheel;
        e.wheelDelta=wheel?WHEEL_DELTA:0;
        CUIWorldView::ApplyInputSettings(s.input);
        Shift(bool(e.modifiers&1));
        s.input.mouse.slow=keys[VK_SHIFT];
        keys[VK_CONTROL]=bool(e.modifiers&2);
        s.input.Handle(e,s.cursorState);
    }
    void Handle(Window::Input m) {
        if (m.type==WM_KEYDOWN || m.type==WM_KEYUP) { Key(m.key,m.type==WM_KEYDOWN,unsigned(m.point)); return; }
        if (m.type==WM_KILLFOCUS || m.type==WM_CANCELMODE || m.type==WM_CAPTURECHANGED) {
            CancelDrag();
            if (m.type!=WM_CAPTURECHANGED) {
                keys.fill(false);
                s.input.mouse.space=false;
                Pointer(MET_MouseExit,0,0,0);
            }
            return;
        }
        if (m.type==WM_MOUSELEAVE) { Pointer(MET_MouseExit,0,0,0);return; }
        POINT pt{short(LOWORD(m.point)),short(HIWORD(m.point))};
        if (m.type==WM_MOUSEWHEEL) ScreenToClient(host.window,&pt);
        auto dx=pt.x-x,dy=pt.y-y;
        if (panelPointer && m.type==WM_MOUSEMOVE && !dx && !dy && s.input.mouse.inside) return;
        panelPointer=false;
        x=pt.x;y=pt.y;
        unsigned state=LOWORD(m.key);
        if (m.type==WM_MBUTTONDOWN || m.type==WM_MBUTTONDBLCLK) { middle=true;return; }
        if (m.type==WM_MBUTTONUP) { middle=false;return; }
        if (middle && m.type==WM_MOUSEMOVE) {
            if (!worldSuspended) v.controller.Scroll({float(dx),float(dy)},false);
            return;
        }
        if (!s.input.mouse.inside) Pointer(MET_MouseEnter,0,state,0);
        switch (m.type) {
        case WM_MOUSEMOVE:
            s.input.mouse.deltaX=dx;s.input.mouse.deltaY=dy;
            Pointer(MET_MouseMotion,0,state,0); break;
        case WM_MOUSEWHEEL: Pointer(MET_WheelRotation,0,state,short(HIWORD(m.key))); break;
        case WM_LBUTTONDOWN: Pointer(MET_ButtonPress,1,state,0); break;
        case WM_LBUTTONDBLCLK: Pointer(MET_ButtonDClick,1,state,0); break;
        case WM_LBUTTONUP: Pointer(MET_ButtonRelease,1,state,0); break;
        case WM_RBUTTONDOWN: Pointer(MET_ButtonPress,3,state,0); break;
        case WM_RBUTTONDBLCLK: Pointer(MET_ButtonDClick,3,state,0); break;
        case WM_RBUTTONUP: Pointer(MET_ButtonRelease,3,state,0); break;
        }
    }
    void Poll() {
        host.Poll();
        if (IsWindowVisible(host.window))
            s.keyboard.foreground=reinterpret_cast<MauiKeyInput::Handle>(GetForegroundWindow());
        std::vector<Window::Input> pending;
        pending.swap(host.events);
        for (auto m:pending) {
            if (host.quit) break;
            // A dialog can open between a world key press and focus loss.
            // Cancel the gesture in both layers even when the UI owns input.
            const bool consumed=intercept && intercept(m);
            if (consumed && m.type>=WM_MOUSEFIRST && m.type<=WM_MOUSELAST &&
                !s.services.controller) panelPointer=true;
            if (!consumed || m.type==WM_KILLFOCUS || m.type==WM_CANCELMODE) Handle(m);
        }
    }
};
using Controls=PlayerControls<Window,stockframe::View>;
} // namespace stockplay
