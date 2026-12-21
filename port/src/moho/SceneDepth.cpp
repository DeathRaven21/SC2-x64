#include "SceneDepth.h"

namespace Moho::draw {
gpg::Vector4 OrthoDepth(const Camera& camera) {
    float nearPlane=-ProjectPoint(camera.inverseProjection,{0,0,0}).z;
    float farPlane=-ProjectPoint(camera.inverseProjection,{0,0,1}).z;
    const float scale=1.f/(nearPlane-farPlane);
    const auto& v=camera.matrices.view.row;
    return {v[0][2]*scale,v[1][2]*scale,v[2][2]*scale,
            nearPlane*scale+v[3][2]*scale};
}
} // namespace Moho::draw