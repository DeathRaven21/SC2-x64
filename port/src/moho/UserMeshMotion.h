#pragma once
#include "AniPose.h"
#include "DrawBox.h"
#include "ScmResource.h"
#include "SpatialTree.h"

namespace Moho {

// A render attachment can use a static parent or its interpolated skeleton.
// The parent pose must be sampled for the current view before resolving a child.
struct UserMeshAttachment {
    VTransform parent{{1,0,0,0},{}};
    CAniPose* skeleton=nullptr;
    int bone=-1;
    VTransform offset{{1,0,0,0},{}};
    bool keepOrientation=false;
    VTransform Resolve() const;
};

class UserMeshMotion {
public:
    void SetTransforms(unsigned tick,const VTransform& previous,const VTransform& current,
                       const RScmResource&,gpg::Vector3 scale,gpg::Vector3 boundsScale={1,1,1},
                       SpatialTreeEntry* entry=nullptr);
    bool Update(unsigned tick,float fraction,const RScmResource&,gpg::Vector3 scale,
                bool animated,const UserMeshAttachment* attachment=nullptr);

    bool SameEndpoints(const VTransform& previous,const VTransform& current) const;
    bool Matches(const VTransform& previous,const VTransform& current) const {
        return mSampled && SameEndpoints(previous,current);
    }
    bool Sampled() const { return mSampled; }
    const VTransform& Transform() const { return mTransform; }
    const gpg::AxisAlignedBox& Bounds() const { return mBounds; }
    const draw::Box3f& Box() const { return mBox; }
    float Radius() const { return mRadius; }
    draw::Box3f ScaledBox(const RScmResource&,gpg::Vector3 scale,
                         gpg::Vector3 boundsScale={1,1,1}) const;              // 0x9e1340
    static VTransform Interpolate(const VTransform&,const VTransform&,float);
private:
    VTransform mPrevious{{1,0,0,0},{}},mCurrent=mPrevious,mTransform=mPrevious;
    unsigned mTick=0;
    float mFraction=-1;
    bool mSampled=false,mActive=true;
    gpg::AxisAlignedBox mBounds{};
    draw::Box3f mBox{};
    float mRadius=0;
};
} // namespace Moho
