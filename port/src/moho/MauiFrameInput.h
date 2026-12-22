#pragma once
#include "MauiEvent.h"
#include <functional>

namespace Moho {
class CMauiControl;
class CMauiFrame;
struct JoystickEvent;

// The second UI system receives events before the Lua control tree.
struct MauiSceneTarget {
    std::function<bool(const MauiEvent&)> handle;
    int mode=0;
};
class MauiFrameInput {
public:
    explicit MauiFrameInput(CMauiFrame& frame) : mFrame(frame) {}
    ~MauiFrameInput();                                                         // 0x9b7010
    CMauiFrame& Frame() { return mFrame; }
    void CapturePointer(bool);                                                 // 0x9b7070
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
