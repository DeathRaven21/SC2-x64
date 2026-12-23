#include "StrategicUnitListeners.h"
#include "StrategicView.h"
#include "UserFrame.h"
#include "UserWorldInput.h"

namespace Moho {
StrategicUnitListeners::StrategicUnitListeners(StrategicView& view)
    : created(view,true),removed(view,false) {
    listeners.Add(created);
    listeners.Add(removed);
}

void StrategicUnitListeners::UnitListener::Attach(UserWorldInput& input) {
    auto* frames=input.Orders().view.frames;
    if (!frames) {
        Unsubscribe();
        return;
    }
    auto& channel=creation?frames->UnitCreated():frames->UnitRemoved();
    channel.Subscribe(*this);
}

void StrategicUnitListeners::UnitListener::OnEvent(UserUnit* unit) {
    if (!unit) return;
    if (creation) view.Created(*unit);
    else view.Removed(*unit);
}

void StrategicUnitListeners::Attach(UserFrameReceiver& frames) {
    frames.UnitCreated().Subscribe(created);
    frames.UnitRemoved().Subscribe(removed);
}
} // namespace Moho
