#include "UserBounds.h"
#include "BeamGeometry.h"
#include "UnitBlueprint.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
gpg::AxisAlignedBox ScaleBox(gpg::AxisAlignedBox bounds,gpg::Vector3 scale) {     // 0x9ebdd0
    for (int i=0;i<3;++i) {
        bounds.low[i]*=scale[i];
        bounds.high[i]*=scale[i];
    }
    return bounds;
}

draw::Box3f CopyBox(const draw::Box3f& source) {                               // 0x9cfc00
    auto b=draw::LoadBox(source);
    for (int i=0;i<3;++i) b.extent[i]=gpg::LoadX87(source.extent[i]);
    return b;
}
} // namespace

void UserBounds::SetScale(const SSTIEntityVariableData& data,const RUnitBlueprint* bp) {
    if (bp) {
        // UserUnit creates the render object with the unit display scale in
        // all three components (0xab6882). The entity record can still hold 1.
        float uniform=gpg::LoadX87(bp->mDisplay.mUniformScale);                // 0xab5440
        mScale={uniform,uniform,uniform};
    } else mScale=data.mUnknown0C;                                             // 0xaab562
}

VTransform UserBounds::Interpolate(const SSTIEntityVariableData& data,float fraction) {
    if (fraction!=mFraction) {
        const auto& prev=data.mTransform44;
        const auto& next=data.mTransform28;
        float t=data.mUnknown60*fraction;
        if (!(t<1)) t=1;
        if (t<0) t=0;
        mTransform.position=prev.position+(next.position-prev.position)*t;
        mTransform.rotation=draw::Rotation::Load(draw::Nlerp(prev.rotation,next.rotation,t));
        // The original compares the incoming fraction with the last scaled,
        // clamped value, including when the playback rate differs from one.
        mFraction=t;
    }
    return VTransform::Load(mTransform);
}

draw::Box3f UserBounds::Model(const SSTIEntityVariableData& data,float fraction,
                              const gpg::AxisAlignedBox* mesh) {
    if (!mesh) return draw::InvalidBox();
    auto pose=Interpolate(data,fraction);
    return CopyBox(draw::TransformBox(ScaleBox(*mesh,mScale),pose));
}

draw::Box3f UserBounds::Selection(const SSTIEntityVariableData& data,float fraction,
                                  const gpg::AxisAlignedBox* mesh,const REntityBlueprint* bp) {
    auto box=Model(data,gpg::LoadX87(fraction),mesh);
    if (bp) {
        // The mesh factors at +0x128 and +0x134 differ from the
        // bracket sizes and center offsets at +0x10c and +0x118.
        box.extent.x*=bp->mSelectionMeshScaleX;
        box.extent.y*=bp->mSelectionMeshScaleY;
        box.extent.z*=bp->mSelectionMeshScaleZ;
        auto axes=draw::RotationAxes(data.mTransform28.rotation);
        box.center=box.center+axes.row[0]*bp->mSelectionMeshOffsetX;
        box.center=box.center+axes.row[1]*bp->mSelectionMeshOffsetY;
        box.center=box.center+axes.row[2]*bp->mSelectionMeshOffsetZ;
    }
    return box;
}
} // namespace Moho
