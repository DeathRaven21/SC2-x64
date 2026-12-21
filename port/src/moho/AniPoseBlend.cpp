#include "AniPose.h"
#include "AnimControl.h"
#include "BeamGeometry.h"
#include "MatrixOps.h"
#include "SimulationTime.h"
#include <algorithm>

namespace Moho {
namespace {
VTransform Lerp(const VTransform& a,const VTransform& b,float t) {
    return {Quaternionf::Load(draw::Nlerp(a.rotation,b.rotation,t)),
            (b.position-a.position)*t+a.position};
}
} // namespace

bool CAniPose::Blend(int index,const AnimControls& controls,VTransform& out) const {
    auto* bone=Bone(index);
    if (!bone) return false;
    if (controls.empty() || (controls.size()==1 && !controls.front())) {
        out=VTransform::Load(bone->BindTransform());
        return false;
    }
    if (controls.size()==1) {
        auto* control=controls.front().get();
        auto weight=control->mFade.mValue;
        if (control->Sample(index,out)) out.position*=mScale;
        else out=VTransform::Load(bone->BindTransform());
        if (!(weight>.99f)) out=Lerp(bone->BindTransform(),out,weight);
        return true;
    }

    auto* a=controls[0].get();
    auto* b=controls[1].get();
    if (controls.size()>2) {
        // Strict comparisons keep the first two controls in a tie.
        a=b=nullptr;
        float first=-1,second=-1;
        for (auto& c:controls) {
            if (!c) continue;
            float w=c->mFade.mValue;
            if (w>first) {
                second=first;
                b=a;
                first=w;
                a=c.get();
            } else if (w>second) {
                second=w;
                b=c.get();
            }
        }
    }
    if (!a || !b) {
        out=VTransform::Load(bone->BindTransform());
        return false;
    }
    float t=b->mFade.mValue/(a->mFade.mValue+b->mFade.mValue);
    if (controls.size()==2) {
        t=t<1 ? t : 1;
        if (t<0) t=0;
    }
    VTransform start,end;
    if (!a->Sample(index,start)) start=bone->BindTransform();
    if (!b->Sample(index,end)) end=bone->BindTransform();
    out=Lerp(start,end,t);
    // Two-control translations are scaled after mixing, even for an
    // unmapped bone whose bind position already includes the scale.
    out.position*=mScale;
    return true;
}

bool CAniPose::Sample(int index,float total,VTransform& out) const {
    if (AnimSettings::disable || total<.001f) {
        auto* bone=Bone(index);
        if (!bone) return false;
        out=VTransform::Load(bone->BindTransform());
        return true;
    }
    return Blend(index,mUserAnims.empty() ? mControls : mUserControls,out);
}

void CAniPose::Update() {
    UpdateFades(SecondsPerTick);
    if (AnimSettings::disable) return;
    float total=0;
    for (auto& c:mControls) total=c->mFade.mValue+total;
    bool active=!mControls.empty() && !(total<.001f);
    for (int i=0;i<mBoneCount;++i) {
        auto& bone=mBones[i];
        if (active && ((bone.mFlags&CAniPoseBone::Animated) || AnimSettings::disableSparseSampling))
            Sample(i,total,bone.mLocal);
        else bone.mLocal=bone.BindTransform();
    }
}

void CAniPose::InterpolateBones(float total,float fraction,const CAniPose& start,
                               const CAniPose& end,int limit,const AnimCamera* camera) {
    int n=std::min({limit,mBoneCount,int(mBones.size()),int(start.mBones.size()),int(end.mBones.size())});
    bool cull=false;
    float factor=0;
    if (!AnimSettings::disableSkeletalLOD && camera) {
        float distance=camera->Distance(mTransform.position);
        draw::Point2 origin{},size{};
        camera->Viewport(origin,size);
        if (auto* root=SourceBone(0)) {
            cull=!(distance<0);
            factor=(root->sphere.radius/(distance*10.f))*size.x;
        }
    }
    using BoneType=CAniPoseBone;
    constexpr auto copied=BoneType::Absolute|BoneType::Visible;
    for (int i=0;i<n;++i) {
        auto& bone=mBones[i];
        auto& a=start.mBones[i];
        auto& b=end.mBones[i];
        bone.mFlags=(bone.mFlags&~(copied|BoneType::Flag4))|BoneType::Dirty|(b.mFlags&copied);
        // Once forced, the new fraction is retained through the remaining bones.
        if ((b.mFlags&BoneType::Flag4) || ((a.mFlags^b.mFlags)&BoneType::Absolute)) fraction=1;
        bone.mOffset=Lerp(a.mOffset,b.mOffset,fraction);
        auto* source=SourceBone(i);
        if (cull && source && !(source->relativeRadius*factor>AnimSettings::skeletalLodBias)) {
            bone.mLocal=VTransform::Load(bone.BindTransform());
            continue;
        }
        Sample(i,total,bone.mLocal);
        if (!AnimSettings::disableManipulatorInput)
            bone.mLocal=VTransform::Load(draw::Compose(bone.mLocal,bone.mOffset));
    }
}

void CAniPose::Interpolate(float fraction,const CAniPose& start,const CAniPose& end,
                          int limit,unsigned tick,const AnimCamera* camera) {
    float total=UpdateInterpolation(fraction);
    if (UpdateUserAnimations(tick,fraction)) total=1;
    InterpolateBones(total,fraction,start,end,limit,camera);
    mBoundingRadius=end.mBoundingRadius>start.mBoundingRadius ? end.mBoundingRadius : start.mBoundingRadius;
}
} // namespace Moho
