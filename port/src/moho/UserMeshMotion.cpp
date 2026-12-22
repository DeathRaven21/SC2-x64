#include "UserMeshMotion.h"
#include "BeamGeometry.h"
#include "MatrixOps.h"
#include <algorithm>
#include <cstring>

namespace Moho {
namespace {
gpg::AxisAlignedBox Scaled(gpg::AxisAlignedBox b,gpg::Vector3 scale) {
    for (int i=0;i<3;++i) {
        b.low[i]*=scale[i];
        b.high[i]*=scale[i];
    }
    return b;
}
} // namespace

VTransform UserMeshAttachment::Resolve() const {
    const auto& base=skeleton ? skeleton->World(bone) : parent;
    auto world=draw::Compose(base,offset);
    if (keepOrientation) world.rotation=offset.rotation;
    return world;
}

VTransform UserMeshMotion::Interpolate(const VTransform& a,const VTransform& b,float fraction) {
    return {draw::Rotation::Load(draw::Nlerp(a.rotation,b.rotation,fraction)),
            a.position+(b.position-a.position)*fraction};
}

bool UserMeshMotion::SameEndpoints(const VTransform& previous,const VTransform& current) const {
    return draw::Equal(mPrevious,previous) && draw::Equal(mCurrent,current);
}

void UserMeshMotion::SetTransforms(unsigned tick,const VTransform& previous,const VTransform& current,
                                   const RScmResource& scm,gpg::Vector3 scale,gpg::Vector3 boundsScale,
                                   SpatialTreeEntry* entry) {                 // 0x9e0a90
    if (Matches(previous,current)) {
        mActive=false;
        return;
    }
    mActive=true;
    mPrevious=previous;
    mCurrent=current;
    mTick=tick;
    mFraction=-1;
    auto b=Scaled(Scaled(scm.Bounds(),scale),boundsScale);                     // 0x9e1200
    mBounds=draw::Enclose(draw::TransformBox(b,previous),draw::TransformBox(b,current));
    if (entry && entry->Attached()) entry->Update(mBounds);
}

draw::Box3f UserMeshMotion::ScaledBox(const RScmResource& scm,gpg::Vector3 scale,
                                      gpg::Vector3 boundsScale) const {
    return draw::TransformBox(Scaled(Scaled(scm.Bounds(),scale),boundsScale),mTransform);
}

bool UserMeshMotion::Update(unsigned tick,float fraction,const RScmResource& scm,gpg::Vector3 scale,
                            bool animated,const UserMeshAttachment* attachment) { // 0x9e0e30
    // The fraction is compared as a word, so signed zeroes are distinct here.
    if (!mActive || !std::memcmp(&fraction,&mFraction,sizeof fraction) ||
        (mSampled && tick==mTick)) return false;
    mSampled=true;
    mFraction=fraction;
    if (attachment) mTransform=attachment->Resolve();
    else if (!animated && draw::Equal(mPrevious,mCurrent)) {
        mTransform=VTransform::Load(mPrevious);
        mActive=false;
    } else mTransform=Interpolate(mPrevious,mCurrent,fraction);
    mBox=ScaledBox(scm,scale);
    mRadius=scm.Size()*std::max({scale.x,scale.y,scale.z})*.5f;
    return true;
}
} // namespace Moho
