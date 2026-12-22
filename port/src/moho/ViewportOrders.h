#pragma once
#include <cstdint>
#include <memory>

namespace Moho {
class CameraImpl;
class UICommandGraph;
class UserFrameReceiver;
namespace draw {
struct Camera;
struct ViewportIndicators;

struct ViewportOrderTarget {
    virtual ~ViewportOrderTarget()=default;
    virtual bool ShiftDown()=0;                                                // wx key 0x132
    virtual std::shared_ptr<UICommandGraph> NewGraph(UserFrameReceiver&)=0;
    virtual void PrepareCursor(const CameraImpl&)=0;
    virtual void DrawGraph(UICommandGraph&,const Camera&,std::uintptr_t context,float fraction)=0;
    virtual void DrawBuildOrders(UserFrameReceiver&,const Camera&)=0;
    virtual void DrawCursor(const CameraImpl&)=0;
};

// The player's shared lookup is weak. A viewport and a command drag can
// independently retain a graph while the other releases its reference.
struct CommandGraphSession {
    std::weak_ptr<UICommandGraph> current;                                     // player +0x420
    std::shared_ptr<UICommandGraph> Acquire(UserFrameReceiver&,ViewportOrderTarget&,bool create);
    void Draw(UserFrameReceiver&,ViewportOrderTarget&,const Camera&,std::uintptr_t,float);
};

struct OrderVisibility {
    bool paused=false;                                                        // player +0x480
    bool pending=false,pendingPause=false;                                    // +0x488,+0x489
    bool localPause=false,local=false;                                        // +0x490,+0x4bc
    bool allowFocusChange=false;                                              // +0x4c8
    bool updateCursor=false,forceOrders=false,suppressOrders=false;             // viewport +0x708,+0x713,+0x75d
    bool joystick=false;                                                      // joy_useJoystickInput
    const int* controllerMode=nullptr;                                        // optional controller +0x54

    bool Paused() const { return local?localPause:(pending?pendingPause:paused); }
    bool ShowsOrders(bool shift,bool secondary=false) const {
        const bool inputAllowed=!joystick || !controllerMode || *controllerMode==1;
        return !secondary && (shift || forceOrders) && !Paused() && !allowFocusChange &&
               !suppressOrders && inputAllowed;
    }
};

struct ViewportOrders {
    CommandGraphSession& session;
    std::shared_ptr<UICommandGraph>& graph;                                    // viewport +0x67c
    void Prepare(const ViewportIndicators&,ViewportOrderTarget&,const OrderVisibility&) const;
    void Draw(const ViewportIndicators&,ViewportOrderTarget&,const OrderVisibility&,
              std::uintptr_t context,float fraction,float elapsed);
};
} // namespace draw
} // namespace Moho
