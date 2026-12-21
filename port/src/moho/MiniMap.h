#pragma once
#include "Camera.h"
#include <memory>
#include <string>

namespace Moho {
struct ID3DTextureSheet;
struct ID3DDeviceResources;
class IResources;
class STIMap;
class UserFrameReceiver;
class UserOrderContext;

namespace draw {
class UnitOverlay;
class VisionPass;

// The HUD owns the rectangle, visibility toggle and mouse events. Use the
// same bounds for drawing, hit testing and mapping the cursor to world X,Z.
class MiniMap {
    std::shared_ptr<ID3DTextureSheet> image;
    unsigned icons=0;
public:
    // For example, "/maps/SC2_MP_001/SC2_MP_001" without the file extension.
    bool Load(ID3DDeviceResources&,const std::string& mapBase);
    bool Ready() const;
    static gpg::Rect2f Content(const STIMap&,gpg::Rect2f bounds);
    static Point2 WorldAt(const STIMap&,gpg::Rect2f bounds,Point2 pixel);

    // Submit after the main world pass, inside the HUD scene. The focus
    // height is the main camera's world-space focus Y.
    bool Draw(UnitOverlay&,UserFrameReceiver&,const UserOrderContext&,const STIMap&,
              const Camera& main,const VisionPass&,gpg::Rect2f bounds,float fraction,
              float focusHeight=0,const IResources* deposits=nullptr,float elapsed=0);
    unsigned IconCount() const { return icons; }
};
} // namespace draw
} // namespace Moho
