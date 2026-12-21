#pragma once
#include "Camera.h"
#include "UserWorldView.h"

namespace Moho {
class UserFrameReceiver;

// The sampling state belongs to a viewport. A panel can use the player's
// scene directly or provide the camera and hit queries of its own view.
struct WorldCursorState {
    WorldCursor current;
    UserFrameReceiver* receiver=nullptr;
    float viewDistance=0,fraction=1;
    bool focused=true,blocked=false;                                          // +0x855, 0x18f4588
    bool padFocus=true,allowTargets=true,allowCommands=true;                  // +0x860, +0x8b4, +0x170
    bool padSnap=true,templateActive=false;
    bool freeze=false;
    ScopedWeakPtr<UserEntity> nearTarget,locked;
    bool onTarget=false;
    std::function<gpg::Vector3(draw::Point2)> terrain;
    std::function<UserEntity*(draw::Point2,float)> pick;
    std::function<bool(UserEntity*)> padTarget;
    std::function<void(const WorldCursor&)> display;
};
} // namespace Moho
