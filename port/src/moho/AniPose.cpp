#include "AniPose.h"
#include "AnimControl.h"
#include "ScmResource.h"
#include "MatrixOps.h"
#include <algorithm>
#include <limits>

namespace Moho {

CAniPose::CAniPose(float scale,std::shared_ptr<RScmResource> mesh)
    : mMesh(std::move(mesh)),mScale(scale),mBoundingRadius(-std::numeric_limits<float>::infinity()) {
    mSkeleton=Skeleton();
    mBones.resize(SourceCount());
    Rebind();
    for (auto& b:mBones) {
        b.mFlags=CAniPoseBone::Visible|CAniPoseBone::Dirty;
        b.mLocal=b.BindTransform();
    }
}

CAniPose::CAniPose(const CAniPose& other) { Copy(other); }

CAniPose& CAniPose::operator=(const CAniPose& other) {
    Copy(other);
    return *this;
}

CAniSkel* CAniPose::Skeleton() const {
    return mMesh ? mMesh->Skeleton().get() : nullptr;
}

int CAniPose::SourceCount() const {
    return mSkeleton ? int(mSkeleton->Bones().size()) : 0;
}

const CAniSkel::Bone* CAniPose::SourceBone(int i) const {
    return i>=0 && i<SourceCount() ? &mSkeleton->Bones()[i] : nullptr;
}

const char* CAniPose::BoneName(int i) const {
    const auto* b=SourceBone(i);
    return b ? b->name.c_str() : nullptr;
}

CAniPoseBone* CAniPose::Bone(int index) {
    return index>=0 && index<mBoneCount ? &mBones[index] : nullptr;
}

const CAniPoseBone* CAniPose::Bone(int index) const {
    return index>=0 && index<mBoneCount ? &mBones[index] : nullptr;
}

void CAniPose::Rebind() { Rebind(std::numeric_limits<int>::max()); }

void CAniPose::Rebind(int count) {
    mSkeleton=Skeleton();
    // Archives store an independent limit for the parent lookup. Reattach
    // all matching records and guard a truncated skeleton or missing mesh.
    int n=std::min(SourceCount(),int(mBones.size()));
    mBoneCount=std::clamp(count,0,n);
    for (int i=0;i<n;++i) {
        auto& b=mBones[i];
        b.mPose=this;
        b.mIndex=i;
        b.mParent=Bone(mSkeleton->Bones()[i].parent);
    }
}

void CAniPose::Copy(const CAniPose& other,bool reset) {
    if (this==&other) return;
    mMesh=other.mMesh;
    mTransform=other.mTransform;
    mScale=other.mScale;
    mBoundingRadius=other.mBoundingRadius;
    mBones.resize(other.mBones.size());
    mUserAnims=other.mUserAnims;
    Rebind();
    for (int i=0;i<mBoneCount;++i) {
        auto& b=mBones[i];
        const auto& source=other.mBones[i];
        b.mLocal=reset ? b.BindTransform() : source.mLocal;
        b.mOffset=reset ? VTransform{{1,0,0,0},{}} : source.mOffset;
        b.mFlags=(b.mFlags&0xe0) | (source.mFlags&(reset ? 0xa : 0x1e)) | CAniPoseBone::Dirty;
    }
    mControls.clear();
    for (auto& control:other.mControls) {
        if (!control) continue;
        auto copy=std::make_shared<AnimControl>(*control);
        if (reset) copy->mUsePreviousTime=false;
        mControls.push_back(std::move(copy));
    }
}

void CAniPose::ResetBones() {
    mSkeleton=Skeleton();
    mBoneCount=std::min(SourceCount(),int(mBones.size()));
    for (int i=0;i<mBoneCount;++i) {
        auto& b=mBones[i];
        b.mLocal=b.BindTransform();
        b.mOffset={{1,0,0,0},{}};
        b.mFlags=(b.mFlags&0xeb)|CAniPoseBone::Dirty;
    }
}

void CAniPose::CopyTransforms(const CAniPose& other) {
    mTransform=VTransform::Load(other.mTransform);
    // Only the prefix addressed by the weighted-bone count is updated.
    unsigned n=mSkeleton ? mSkeleton->WeightedBoneCount() : 0;
    for (unsigned i=0;i<n && i<mBones.size() && i<other.mBones.size();++i) {
        auto& b=mBones[i];
        auto& source=other.mBones[i];
        b.mLocal=VTransform::Load(source.mLocal);
        b.mOffset=VTransform::Load(source.mOffset);
        b.mFlags=(b.mFlags&0xe0) | (source.mFlags&0x1e) | CAniPoseBone::Dirty;
    }
}

bool CAniPose::IsVisible(int i) const {
    auto* b=Bone(i);
    return b && b->IsVisible();
}

void CAniPose::SetVisible(int i,bool value,bool recursive) {
    if (auto* b=Bone(i)) b->SetVisible(value,recursive);
}

void CAniPose::MarkAnimated(int index) {
    while (auto* b=Bone(index)) {
        b->mFlags|=CAniPoseBone::Animated;
        auto* source=b->Source();
        if (!source) break;
        index=source->parent;
    }
}

void CAniPose::Invalidate(int index) {
    if (index<0 || std::size_t(index)>=mBones.size()) return;
    auto* b=&mBones[index];
    if (b->mFlags&CAniPoseBone::Dirty) return;
    b->mFlags|=CAniPoseBone::Dirty;
    for (auto i=std::size_t(index+1);i<mBones.size();++i) {
        auto& child=mBones[i];
        if (child.mParent && child.mParent->mFlags&CAniPoseBone::Dirty)
            child.mFlags|=CAniPoseBone::Dirty;
    }
}

void CAniPose::SetTransform(const VTransform& transform) {
    if (draw::Equal(mTransform,transform)) return;
    mTransform=VTransform::Load(transform);
    for (auto& b:mBones) {
        if (b.mFlags&CAniPoseBone::Absolute) continue;
        if (!b.mParent || b.mParent->mFlags&CAniPoseBone::Dirty) b.mFlags|=CAniPoseBone::Dirty;
    }
}

const VTransform& CAniPose::World(int i) {
    auto* b=Bone(i);
    return b ? b->World() : mTransform;
}
bool CAniPose::AddControl(const std::shared_ptr<AnimControl>& control) {
    if (!control) return false;
    auto position=std::find_if(mControls.begin(),mControls.end(),[&](auto& c) {
        return c->mId>control->mId;
    });
    mControls.insert(position,control);
    Invalidate(0);
    return true;
}

bool CAniPose::RemoveControl(int id) {
    auto it=std::find_if(mControls.begin(),mControls.end(),[id](auto& c) { return c->mId==id; });
    if (it!=mControls.end()) {
        mControls.erase(it);
        return true;
    }
    // The original invalidates only when no matching control was removed.
    Invalidate(0);
    return false;
}

bool CAniPose::FindControl(int id,std::shared_ptr<AnimControl>& out) const {
    for (const auto& c:mControls) {
        if (c->mId!=id) continue;
        out=c;
        return true;
    }
    return false;
}
} // namespace Moho
