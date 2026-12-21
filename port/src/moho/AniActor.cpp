#include "AniActor.h"
#include "BuilderArm.h"
#include "DebugDraw.h"
#include "gpg/Str.h"

namespace Moho {
namespace {
using Node=gpg::DListNode;
using Manip=IAniManipulator;

Manip* Owner(Node* p) { return static_cast<Manip::Link*>(p)->owner; }

template<class F> void ForEach(Node& head,F fn) {
    for (auto* p=head.mNext;p!=&head;) {
        auto* m=Owner(p);
        p=p->mNext;                                                          // fn may remove this entry
        fn(*m);
    }
}

bool HasBone(const Manip& m,int index) {                                      // 0x713480
    for (auto& bone:m.mBones) if (bone.index==index) return true;
    return false;
}

bool Matches(const CAniPose* pose,int index,const char* pattern) {
    auto* name=pose ? pose->BoneName(index) : nullptr;                         // 0x711fb0
    return name && gpg::STR_WildMatch(name,pattern)==1;
}

bool HasBone(const Manip& m,const CAniPose* pose,const char* pattern) {        // 0x7134b0
    for (auto& bone:m.mBones) if (Matches(pose,bone.index,pattern)) return true;
    return false;
}

template<class F> void Enable(Manip& m,bool enabled,F matches) {
    for (auto& bone:m.mBones) {
        if (!matches(bone.index)) continue;
        if (enabled) bone.flags|=0x8000;
        else bone.flags&=0x7fff;
        break;                                                               // first match in each manipulator
    }
}
} // namespace

CAniActor::CAniActor() : mPose(std::make_shared<CAniPose>()) {}
CAniActor::CAniActor(const Pose& current,const Pose& previous)
    : mPose(current),mPrevious(previous) {}
CAniActor::~CAniActor() {
    while (!mManipulators.Empty()) delete Owner(mManipulators.mNext);
}

void CAniActor::SetPoses(const Pose& current,const Pose& previous) {
    mPose=current;
    mPrevious=previous;
}
void CAniActor::AdvancePose() {
    mPose.swap(mPrevious);
    mPose=std::make_shared<CAniPose>();
    if (mPrevious) mPose->Copy(*mPrevious);
}

void CAniActor::Update(const VTransform& transform) {
    if (!mPose) return;
    mPose->ResetBones();
    mPose->SetTransform(transform);
    auto* p=mManipulators.mNext;
    auto update=[&] {
        auto* m=Owner(p);
        p=p->mNext;
        if (m->mEnabled) m->Update();
    };
    while (p!=&mManipulators && Owner(p)->Last()) update();
    mPose->Update();
    while (p!=&mManipulators) update();
}

void CAniActor::Insert(IAniManipulator& m) {
    auto* head=&mManipulators;
    auto* before=head->mNext;
    if (!m.Last()) {
        for (;before!=head;before=before->mNext) {
            auto* other=Owner(before);
            if (m.mPriority<other->mPriority || other->Last()) break;
        }
    }
    m.mLink.MoveToTailOf(before);
}

void CAniActor::SetBoneEnabled(int index,bool enabled) {
    ForEach(mManipulators,[&](Manip& m) {
        Enable(m,enabled,[&](int n) { return n==index; });
    });
}

void CAniActor::SetBoneEnabled(const char* pattern,bool enabled) {
    ForEach(mManipulators,[&](Manip& m) {                                     // 0x713380
        Enable(m,enabled,[&](int n) { return Matches(mPose.get(),n,pattern); });
    });
}

void CAniActor::DestroyForBone(int index) {
    ForEach(mManipulators,[&](Manip& m) { if (HasBone(m,index)) delete &m; });
}
void CAniActor::DestroyForBone(const char* pattern) {
    ForEach(mManipulators,[&](Manip& m) { if (HasBone(m,mPose.get(),pattern)) delete &m; });
}
void CAniActor::Destroy(IAniManipulator* target) {
    for (auto* p=mManipulators.mNext;p!=&mManipulators;p=p->mNext)
        if (Owner(p)==target) {
            delete target;
            return;
        }
}

void CAniActor::DrawSkeleton(draw::DebugDraw& out) const {
    if (!showSkeletons || !mPose || !mPose->Skeleton()) return;
    const auto& bones=mPose->Skeleton()->Bones();
    std::vector<gpg::Vector3> points(bones.size());
    for (int i=0;i<int(bones.size());++i) {
        const auto world=mPose->World(i).ToMatrix();
        auto& v=points[i];
        v={world.row[3][0],world.row[3][1],world.row[3][2]};
        if (i>0 && bones[i].parent>=0 && bones[i].parent<int(points.size()))
            out.Line(points[bones[i].parent],v,0xff00ffff);
        if (showBoneNames) out.labels.push_back({v,bones[i].name,12,0xffffffff});
    }
}
} // namespace Moho
