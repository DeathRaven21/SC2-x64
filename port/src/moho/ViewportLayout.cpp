#include "ViewportLayout.h"
#include "CameraImpl.h"
#include "Joystick.h"
#include "MauiControl.h"
#include "StrategicSettings.h"
#include "UserWorldView.h"
#include "gpg/Log.h"

namespace Moho::draw {
void ViewportLayout::Prepare(const CMauiControl& control,const ViewportIndicators& view,
                             WorldCursor& cursor,bool updateCursor) {
    Point2 p{control.mLeft.Get(),control.mTop.Get()};
    Point2 extent{control.mWidth.Get(),control.mHeight.Get()};
    if (origin.x!=p.x || origin.y!=p.y || size.x!=extent.x || size.y!=extent.y) {
        origin=p;
        size=extent;
        view.CurrentCamera().SetViewport(p,extent);
        if (Joystick::Get().useJoystickInput && updateCursor) {
            view.CurrentCamera().GetViewport(p,extent);
            WorldCursor next=cursor;
            next.feedback.x=p.x+extent.x*.5f;
            next.feedback.y=p.y+extent.y*.5f;
            cursor=next;
            gpg::LOG_Printf("Resize: Reticle now at (%f,%f)",next.feedback.x,next.feedback.y);
        }
    }
    // The camera may cross the threshold without a change of layout.
    CheckPivot(view.CurrentCamera(),resetPending);
}

void ViewportLayout::CheckPivot(CameraImpl& camera,bool& pending) {
    if (camera.Distance()>=StrategicSettings::zoomLowerBound &&
        !defaultIndicators.freeCamera && pending) {
        camera.Reset();
        pending=false;
    }
}
} // namespace Moho::draw
