#pragma once
#include "ViewportIndicators.h"

namespace Moho {
class CMauiControl;
struct WorldCursor;
namespace draw {

// A world view retains its last layout independently of the camera. Several
// views can share one camera, including a secondary display.
struct ViewportLayout {
    Point2 origin{},size{};                                                    // viewport +0x08..14
    bool resetPending=false;                                                  // viewport +0x70e

    // Called after the displayed zoom advances, also on unchanged viewports.
    static void CheckPivot(CameraImpl&,bool& pending);
    void Prepare(const CMauiControl&,const ViewportIndicators&,WorldCursor&,
                 bool updateCursor);                                          // 0xc20740
};
} // namespace draw
} // namespace Moho
