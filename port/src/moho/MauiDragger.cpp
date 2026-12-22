#include "MauiDragger.h"
#include "MauiControl.h"

namespace Moho {
namespace {
ScopedWeakPtr<IMauiDragger> active;
int key=0;
} // namespace

MauiEvent MAUI_MakePointerEvent() {
    MauiEvent event;
    event.type=EMauiEventType(0);
    event.x=event.y=-1;
    return event;
}
IMauiDragger* MAUI_GetDragger() { return active.Get(); }
void MAUI_SetDragger(CMauiControl* frame,IMauiDragger* dragger,const MauiEvent* event) {
    if (dragger==active.Get()) return;
    // The previous dragger can destroy its replacement from OnCancel.
    ScopedWeakPtr<IMauiDragger> incoming(dragger);
    if (auto* previous=active.Get()) previous->OnCancel();
    active.Set(incoming.Get());
    if (frame) frame->CapturePointer(active.Get()!=nullptr);
    key=active.Get() && event?event->keyCode:0;
}
int MAUI_DragKey() { return key; }
} // namespace Moho
