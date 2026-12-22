#pragma once
#include "Camera.h"
#include "DrawBounds.h"
#include <vector>

namespace Moho::draw::shadow {

struct Quality {
    int size;
    float nearSpan,farSpan,bias,slope;
    static Quality Select(int fidelity);                                      // 0xa0c640
};
struct Settings {
    Quality quality=Quality::Select(2);
    float fitPercent=88.f;
    bool clip=true;
    bool overrideDepth=false;                                               // 0x18ca5b4
    float depthOverride=0;
};
struct Caster {
    Box3f box;
    float radius;
};

struct Projection {
    gpg::Matrix4 render,sample,ortho,compare;
    std::vector<unsigned> indices;
};

// A directional light sweeps each caster toward the receiving surface.
// Query the spatial tree with this frustum and the player's original LOD
// plane, then refine the candidate set using their sampled bounds.
class LightView {
public:
    void Set(const Camera&,gpg::Vector3 sun);                                 // 0xa0d150
    bool Fit(const Camera&,float depth,float distance,float maximum,const Settings&,
             const std::vector<Caster>&,Projection&) const;
    const Frustum& Volume() const { return volume; }
private:
    Frustum volume;
    gpg::Matrix4 light{};
    gpg::Vector3 direction{};
    float facing=0;
};
} // namespace Moho::draw::shadow
