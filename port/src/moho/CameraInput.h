#pragma once
#include "gpg/Geometry.h"
#include <functional>

namespace Moho {
struct WorldCursor;
struct WorldController;
namespace draw { struct DebugDraw; }
class Joystick;

// Values shared by a local player's cameras. The Lua default table writes
// the same fields as the console controls.
struct CameraControls {
    float panSpeed=1,keyPanSpeed=1,joyPanSpeed=1;
    bool fixedDistance=true;
    float joyZoomSpeed=1,joyNearPan=600,joyMidPan=480,joyFarPan=360;
    float joyDetach=3,joyAcceleration=4;
    float projectileTimeout=6,minNearClip=.5f;
    bool zoomSlowDown=false,fpsMode=false,snapLine=false;
    bool showStats=false,showFocus=false,showTarget=false;
};

// A camera borrows the session's cursor and controller. The host implements
// pointer feedback and optional debug rendering.
struct CameraInput {
    WorldCursor* cursor=nullptr;
    Joystick* joystick=nullptr;
    bool allowFocusChange=false;
    std::function<void(int,int)> movePointer;
    draw::DebugDraw* debug=nullptr;
    const WorldController* controller=nullptr;
    bool Vibrating() const;                                                   // 0x9b9600
};

struct CameraPad {
    bool mouseMode=false;                                                      // +0x50
    float zoomScale=1;                                                         // +0x58
    gpg::Vector3 previousFocus{},previousGoal{};                               // +0xbd8, +0xbe4
    float follow=1;                                                            // +0xbfc
    bool scrolled=false;                                                       // +0xc00
    float driftRadiusSquared=62500;                                            // +0xc04
    float blend=1,threshold=300,initialBlend=.1f;                              // +0x10d8..+0x10e0
};
} // namespace Moho