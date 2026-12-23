#pragma once
#include "SessionListeners.h"

namespace Moho {
class StrategicView;
class UserFrameReceiver;
class UserUnit;

// The two listeners share the active view and subscribe to separate
// channels. Attaching again moves their links out of the previous rings.
class StrategicUnitListeners {
    struct UnitListener final : ISessionListener,Listener<UserUnit*> {
        StrategicView& view;
        bool creation;
        UnitListener(StrategicView& v,bool onCreate):view(v),creation(onCreate) {}
        void Attach(UserWorldInput&) override;                                // 0xc14b20, 0xc14bb0
        void Detach(UserWorldInput&) override { Unsubscribe(); }              // 0xc14b70, 0xc14c00
        void OnEvent(UserUnit*) override;                                     // 0xc14b10, 0xc14ba0
    };
    UnitListener created,removed;
    SessionListenerList listeners;
public:
    explicit StrategicUnitListeners(StrategicView&);                           // 0xc14c30, 0xc14d60
    void Attach(UserWorldInput& input) { listeners.Attach(input); }
    void Detach(UserWorldInput& input) { listeners.Detach(input); }
    void Attach(UserFrameReceiver&);                                           // 0xc16637
    void Detach() { created.Unsubscribe();removed.Unsubscribe(); }
};
} // namespace Moho
