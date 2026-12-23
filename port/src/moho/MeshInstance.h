#pragma once
#include "MeshRenderer.h"
#include "UserModelView.h"

namespace Moho::draw {

// Multiple instances share one cached LOD list. Colors, transform, animation
// endpoints and the palette are private to each instance.
class MeshInstance final : public MeshRenderer::Owner {
    friend class MeshRenderer;
    MeshInstance(MeshRenderer&,std::shared_ptr<Mesh>,unsigned tick,
                 unsigned primaryColor,unsigned secondaryColor,
                 const gpg::Vector3& scale,bool animated);                    // 0x9dff90
    std::shared_ptr<Mesh> mesh;
    float order=-1;
public:
    void ResetStreams(bool release) override { mesh->ResetStreams(release); }
    const auto& Resource() const { return mesh; }
    float Order() const { return order; }
    UserModelBounds Bounds() const;
    // Return true when the static render pose and its cached bounds changed.
    bool SampleStatic(unsigned frame,float fraction);                            // 0x9e0e30

    UserMesh model;
    SpatialTreeEntry entry;                                                   // 0x9e05e0
};

} // namespace Moho::draw
