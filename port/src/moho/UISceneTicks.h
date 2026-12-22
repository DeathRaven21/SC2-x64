#pragma once
#include "UISceneDisplay.h"
#include "MauiEvent.h"

namespace Moho::ui {
class SceneStack;

// Hooks run after scene updates, before the analog repeat. Hook changes
// during dispatch take effect on the next enabled frame.
class SceneTicks {
    SceneDisplay::Callbacks<float> callbacks;
    double Seconds() const;
    void Repeat();
public:
    using Callback=void(*)(float);
    static inline float analogRepeatRate=.3f;                                 // 0x152b200
    bool enabled=true;                                                        // 0x18f2529
    float rate=.3f,deadline=0;                                                  // 0x18f2534,38
    bool navigation=false,leftBlocked=false,rightBlocked=false;                 // 0x18f253c..3e
    Element* focus=nullptr;                                                   // 0x18f252c, borrowed
    std::function<bool(Element&,const MauiEvent&)> handle;                     // slot +0x14
    ActionSink actions;
    std::function<double()> clock;

    void Register(Callback fn) { callbacks.Add(fn); }                           // 0xb27530
    void Unregister(Callback fn) { callbacks.Remove(fn); }                      // 0xb275d0
    void Update(float elapsed,SceneStack* stack=nullptr);                      // 0xb26500
    bool Dispatch(Element&,const MauiEvent&);                                 // 0xb11c10
    void SetFocus(Element* target);                                           // 0xb28320
    void ResetRate() { rate=analogRepeatRate; }                                // 0xb28400
    void Delay() { deadline=float(Seconds()+rate); }                          // 0xb28420
    bool Ready() const { return Seconds()>=deadline; }                        // 0xb28460
    bool Navigating() const { return navigation; }                            // 0xb11460
    bool LeftBlocked() const { return leftBlocked; }                           // 0xb11470
    bool RightBlocked() const { return rightBlocked; }                         // 0xb11480
};
} // namespace Moho::ui