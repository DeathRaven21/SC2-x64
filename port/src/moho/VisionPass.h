#pragma once
#include "TerrainView.h"
#include "VisionDB.h"
#include <optional>

namespace Moho {
class UserFrameReceiver;

namespace draw {

// One instance for each view. Attach a map-sized VisionDB to the receiver
// before the first frame so it can track units entering and leaving vision.
class VisionPass {
    using Renderer=gpg::gal::Renderer;
    using Target=gpg::gal::RenderTarget;
    struct Resources;
    std::unique_ptr<Resources> resources;
    bool enabled=false;
    gpg::Vector3 fogHeight{},intelHeight{};
public:
    VisionPass();
    ~VisionPass();
    VisionPass(const VisionPass&)=delete;
    VisionPass& operator=(const VisionPass&)=delete;

    bool ReadInfo(const gpg::Bdf&);                                          // 0xa850e0, 0xa854d0

    gpg::Vector3 FogHeight() const { return fogHeight; }
    gpg::Vector3 IntelHeight() const { return intelHeight; }
    float shrink=.5f;                                                        // ren_FogOfWarShrink
    std::optional<bool> fogOverride;                                         // fogOfWarOverride

    // Supply the resulting frame and targets to TerrainView::Draw. The mask
    // is owned here and remains valid until the next call or device reset.
    bool Project(Renderer&,ShaderPrograms&,const UserFrameReceiver&,const Camera&,
                 float fraction,TerrainFrame&,TerrainTargets&);
    // After scene geometry and effects, before player overlays.
    bool Composite(Renderer&,ShaderPrograms&,const TerrainView&);
    std::shared_ptr<gpg::gal::RenderTarget> Mask() const;
    bool Enabled() const { return enabled; }
    void Reset();
};
} // namespace draw
} // namespace Moho
