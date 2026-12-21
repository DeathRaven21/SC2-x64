#include "AniPose.h"
#include "BoundsTree.h"
#include "MatrixOps.h"
#include "OrderedFloat.h"
#include "WirePrimitives.h"
#include <cstring>

namespace Moho {
namespace {
// 0x5f8ae0. Identity tests use the bit pattern, including signed zero.
bool Identity(const Quaternionf& q) {
    return !std::memcmp(&q,&draw::IdentityRotation,sizeof q);
}
} // namespace

void CAniPoseBone::SetVisible(bool value,bool recursive) {
    if (recursive && mPose)
        for (auto& child:mPose->mBones)
            if (child.mParent==this) child.SetVisible(value,true);
    if (value) mFlags|=Visible;
    else mFlags&=~Visible;
}

const CAniSkel::Bone* CAniPoseBone::Source() const {
    auto* skel=mPose ? mPose->Skeleton() : nullptr;
    return skel && unsigned(mIndex)<skel->Bones().size() ? &skel->Bones()[mIndex] : nullptr;
}

VTransform CAniPoseBone::BindTransform() const {
    auto* source=Source();
    if (!source) return {{1,0,0,0},{}};
    return {Quaternionf::Load(source->local.rotation),source->local.position*mPose->mScale};
}

const VTransform& CAniPoseBone::World() {
    if (mFlags&Dirty) {
        if ((mFlags&Absolute) || !mPose) mWorld=VTransform::Load(mLocal);
        else {
            const auto& parent=mParent ? mParent->World() : mPose->mTransform;
            mWorld=VTransform::Load(draw::Compose(parent,mLocal));
        }
        mFlags&=~Dirty;
    }
    return mWorld;
}

namespace {
template<class F>
void RotatePair(const Quaternionf& q,Quaternionf& local,Quaternionf& offset) {
    // Both products post-multiply q. The original scalar instruction
    // sequences accumulate the terms in slightly different orders.
    const auto [s,u,v,t]=draw::detail::Components<F>(q);
    const auto [w,x,y,z]=draw::detail::Components<F>(local);
    local={s*w-u*x-v*y-t*z,t*y+x*s+u*w-z*v,z*u+y*s+v*w-t*x,v*x+z*s+t*w-y*u};
    const auto [a,b,c,d]=draw::detail::Components<F>(offset);
    offset={a*s-b*u-c*v-d*t,c*t+a*u+b*s-d*v,a*v+d*u+c*s-b*t,a*t+b*v+d*s-c*u};
}
} // namespace

void CAniPoseBone::Rotate(const Quaternionf& q) {
    if (Identity(q)) return;
    if (draw::detail::HasNaN(q) || draw::detail::HasNaN(mLocal.rotation) ||
        draw::detail::HasNaN(mOffset.rotation))
        RotatePair<draw::detail::OrderedFloat>(q,mLocal.rotation,mOffset.rotation);
    else
        RotatePair<float>(q,mLocal.rotation,mOffset.rotation);
    if (mPose) mPose->Invalidate(mIndex);
}

void CAniPoseBone::Translate(const gpg::Vector3& delta) {
    if (!draw::CompareVectorBytes(delta,{})) return;
    mLocal.position=mLocal.position+mLocal.rotation.Rotate(delta);
    mOffset.position=mOffset.position+mOffset.rotation.Rotate(delta);
    if (mPose) mPose->Invalidate(mIndex);
}

void CAniPoseBone::Transform(const VTransform& delta) {
    if (Identity(delta.rotation) && !draw::CompareVectorBytes(delta.position,{})) return;
    mLocal=VTransform::Load(draw::Compose(mLocal,delta));
    mOffset=VTransform::Load(draw::Compose(mOffset,delta));
    if (mPose) mPose->Invalidate(mIndex);
}

void CAniPoseBone::SetTransform(const VTransform& transform) {
    mLocal=VTransform::Load(transform);
    mOffset=VTransform::Load(transform);
    if (mPose) mPose->Invalidate(mIndex);
}

void CAniPoseBone::SetAbsolute() {
    mFlags|=Absolute;
    if (mPose) mPose->Invalidate(mIndex);
}
} // namespace Moho
