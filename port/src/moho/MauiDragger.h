#pragma once
#include "MauiEvent.h"

namespace Moho {
class CMauiControl;
class IMauiDragger : public WeakObject {
public:
    virtual ~IMauiDragger()=default;
    virtual void OnMove(float,float) {}                                       // 0x98d330
    virtual void OnMove(const MauiEvent&) {}                                  // 0x98d320
    // A host can lend stack storage. Drop capture links on the default
    // release path and let the owner reclaim the native object.
    virtual void OnRelease(const MauiEvent&) { WEAK_InvalidateAll(mWeakHead); } // 0x98d340
    virtual void OnCancel() { WEAK_InvalidateAll(mWeakHead); }                 // 0x98d360
    static IMauiDragger* FromWeakHead(WeakLink** head) {
        return static_cast<IMauiDragger*>(reinterpret_cast<WeakObject*>(head));
    }
};

MauiEvent MAUI_MakePointerEvent();                                            // 0x983120
IMauiDragger* MAUI_GetDragger();                                               // 0x98d560
void MAUI_SetDragger(CMauiControl* frame,IMauiDragger*,const MauiEvent*);     // 0x98d580
int MAUI_DragKey();
} // namespace Moho
