#pragma once
#include "MauiEvent.h"
#include "MauiMouse.h"
#include <utility>
#include <vector>
#include <functional>

namespace Moho {
class CMauiControl;
class CMauiFrame;
struct JoystickEvent;
namespace ui { class Scene;struct Element; }

// Scene and Lua controls use separate focus pointers. The scene can take
// joystick priority while a Lua control handles the keyboard.
struct MauiSceneTarget {
    std::function<bool(const MauiEvent&)> handle;
    int mode=0;
    std::function<void()> onKeyboardFocusChange{};
    std::function<void()> onLoseKeyboardFocus{};
    void AcquireKeyboardFocus(bool blocksKeyDown=true);                        // 0xb12160
    void AbandonKeyboardFocus();                                               // 0xb12190
    ~MauiSceneTarget();
};

// Window and scene services are borrowed for the current event. A resolved
// target can remain hovered between events and clears that link at destruction.
struct MauiMouseHost {
    std::vector<ui::Scene*> scenes;
    std::function<MauiSceneTarget*(ui::Element&)> resolve;
    CMauiFrame* sceneRoot=nullptr;                                             // 0x18f25b0
    MauiSceneTarget* releaseTarget=nullptr;                                    // 0x18f2568
    std::function<void(int&,int&)> screenToClient;
    std::function<std::pair<float,float>()> position;
    std::function<bool()> trackMotion;
    std::function<void(float,float)> onMotion;
    lua_State* userState=nullptr;                                              // defaults to the frame's VM
};
struct MauiKeyEvent {
    EMauiEventType type;
    int keyCode=0,rawKeyCode=0;
    bool shift=false,control=false,alt=false;
    bool skipped=false;
};
// Both frame focus and the in-match HUD consume the same mapped sample.
bool MAUI_MakeJoystickEvent(MauiEvent&,const JoystickEvent&);
class MauiFrameInput {
public:
    explicit MauiFrameInput(CMauiFrame& frame) : mFrame(frame) {}
    ~MauiFrameInput();                                                         // 0x9b7010
    CMauiFrame& Frame() { return mFrame; }
    void CapturePointer(bool);                                                 // 0x9b7070
    void RefreshHover(const MauiMouseHost&);                                  // 0x9b6dc0
    void HandleMouse(MauiMouseEvent&,const MauiMouseHost&);                  // 0x9b70e0
    void HandleKey(MauiKeyEvent&);                                            // 0x9b77d0, 0x9b78e0, 0x9b79f0
    void HandleJoystick(const JoystickEvent&);                                // 0x9b7b00
    static CMauiControl* HoveredControl();                                     // 0x9b70c0
    static MauiSceneTarget* HoveredScene();                                    // 0x9b70d0
    static bool HasCapture();

    std::function<void(bool)> capture;
    MauiSceneTarget* joystickFocus=nullptr;                                    // borrowed
    bool disabled=false;
private:
    CMauiFrame& mFrame;
};
} // namespace Moho
