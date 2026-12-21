#pragma once
#include "AniPose.h"
#include "gpg/DListNode.h"

namespace Moho {
class IAniManipulator;
namespace draw { struct DebugDraw; }

// Both poses are shared with the simulation state. Each manipulator unlinks
// itself on destruction, so destroying the actor releases only those left.
class CAniActor {                                                            // 0x154a9e4
public:
    using Pose=std::shared_ptr<CAniPose>;
    CAniActor();                                                              // 0x712180
    CAniActor(const Pose& current,const Pose& previous);                       // 0x712220
    CAniActor(const CAniActor&)=delete;
    CAniActor& operator=(const CAniActor&)=delete;
    ~CAniActor();                                                             // 0x712270
    void SetPoses(const Pose& current,const Pose& previous);                   // 0x712360
    void AdvancePose();                                                       // 0x7123d0
    void Update(const VTransform&);                                           // 0x712460
    void DrawSkeleton(draw::DebugDraw&) const;                                 // 0x7124f0, 0x712500

    void Insert(IAniManipulator&);                                            // 0x712950
    void SetBoneEnabled(int index,bool);                                      // 0x7127b0
    void SetBoneEnabled(const char* pattern,bool);                            // 0x712830
    void DestroyForBone(int index);                                           // 0x712870
    void DestroyForBone(const char* pattern);                                 // 0x7128c0
    void Destroy(IAniManipulator*);                                           // 0x712910

    inline static bool showSkeletons=false,showBoneNames=false;
    Pose mPose,mPrevious;                                                      // +0, +8
    gpg::DListNode mManipulators;                                              // +0x10
};
} // namespace Moho
