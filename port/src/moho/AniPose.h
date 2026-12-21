#pragma once
#include "AniSkel.h"
#include "TransformReflect.h"
#include <cstdint>

namespace Moho {
class AnimControl;
class CAniPose;
struct SSTIUserThreadAnimationInfo;

struct AnimSettings {
    inline static bool disable=false;
    inline static float skeletalLodBias=1.f;
    inline static bool disableSkeletalLOD=false;
    inline static bool disableSparseSampling=false;
    inline static bool disableManipulatorInput=false;
};

// Borrowed WorldCamera methods used by skeletal LOD.
struct AnimCamera {
    virtual float Distance(const gpg::Vector3&) const=0;                        // +0x9c
    virtual void Viewport(draw::Point2& origin,draw::Point2& size) const=0;     // +0x10
protected:
    ~AnimCamera()=default;
};

using AnimControls=std::vector<std::shared_ptr<AnimControl>>;
struct SAnimInterp {
    float mTime[2]{},mWeight[2]{};
    std::shared_ptr<AnimControl> mControl;
    int mId=0;
};
struct SUserThreadAnim {
    float mTime=0,mRate=0,mStartTick=0;
    std::shared_ptr<AnimControl> mControl;
    int mId=0;
};

class CAniPoseBone {
public:
    enum : std::uint8_t { Dirty=1,Visible=2,Flag4=4,Animated=8,Absolute=16 };
    VTransform mWorld{{1,0,0,0},{}};
    VTransform mLocal{{1,0,0,0},{}};
    VTransform mOffset{{1,0,0,0},{}};
    CAniPose* mPose=nullptr;
    CAniPoseBone* mParent=nullptr;
    int mIndex=-1;
    std::uint8_t mFlags=Dirty|Visible|Animated;                                // 0x5fd470

    bool IsVisible() const { return mFlags&Visible; }
    void SetVisible(bool value,bool recursive);                                // 0x5f0f90
    const CAniSkel::Bone* Source() const;                                      // 0x5fd5b0
    VTransform BindTransform() const;                                          // 0x5fd510
    const VTransform& World();                                                 // 0x5f1450
    void Rotate(const Quaternionf&);                                           // 0x5f1020
    void Translate(const gpg::Vector3&);                                       // 0x5f1280
    void Transform(const VTransform&);                                         // 0x5f1320
    void SetTransform(const VTransform&);                                      // 0x5f13d0
    void SetAbsolute();                                                       // 0x5f1430
};

struct alignas(16) SkinMatrix {
    Vector4f row[3];
};
static_assert(sizeof(SkinMatrix)==48);

class CAniPose {
public:
    CAniPose()=default;                                                        // 0x5fd3b0
    CAniPose(float scale,std::shared_ptr<RScmResource>);                       // 0x5ede50
    CAniPose(const CAniPose&);                                                 // 0x5ee160
    CAniPose& operator=(const CAniPose&);                                      // 0x5ee210
    ~CAniPose()=default;                                                       // 0x5ee220
    void Copy(const CAniPose&,bool reset=false);                               // 0x5ee3f0, 0x5ee8a0
    void CopyTransforms(const CAniPose&);                                      // 0x5eede0
    void ResetBones();                                                         // 0x5eec80
    void Rebind();
    void Rebind(int count);
    CAniSkel* Skeleton() const;                                                // 0x5ee370
    const CAniSkel::Bone* SourceBone(int) const;                               // 0x5ee380
    int SourceCount() const;                                                   // 0x5ee3c0
    const char* BoneName(int) const;                                           // 0x5f0340
    CAniPoseBone* Bone(int);                                                   // 0x5eff70
    const CAniPoseBone* Bone(int) const;                                       // 0x5eff90
    bool IsVisible(int) const;                                                 // 0x5eff50
    void SetVisible(int index,bool value,bool recursive);                      // 0x5ee7f0
    void MarkAnimated(int index);                                              // 0x5ef6f0
    void Invalidate(int index=0);                                              // 0x5efec0, 0x5efed0
    void SetTransform(const VTransform&);                                      // 0x5ee810
    const VTransform& World(int index);                                        // 0x5effb0

    void BuildInterpolation(CAniPose& start,CAniPose& end);                   // 0x5ef750
    float UpdateInterpolation(float fraction);                                // 0x5ef9a0
    void SyncUserAnimations(const std::vector<SSTIUserThreadAnimationInfo>&);  // 0x5ef150
    bool UpdateUserAnimations(unsigned tick,float fraction);                   // 0x5ef610
    void UpdateFades(float dt);                                               // 0x5efde0

    void InterpolateBones(float total,float fraction,const CAniPose& start,
                          const CAniPose& end,int limit,const AnimCamera* camera=nullptr); // 0x5efa60
    void Interpolate(float fraction,const CAniPose& start,const CAniPose& end,
                     int limit,unsigned tick,const AnimCamera* camera=nullptr); // 0x5efd60
    bool GetSkinMatrix(int index,float scale,SkinMatrix& result);             // 0x5effe0
    void Update();                                                            // 0x5f0470
    bool Sample(int bone,float total,VTransform& out) const;                   // 0x5f05e0
    bool Blend(int bone,const AnimControls&,VTransform& out) const;            // 0x5f06a0

    bool AddControl(const std::shared_ptr<AnimControl>&);                       // 0x5f0380
    bool RemoveControl(int id);                                               // 0x5f03d0
    bool FindControl(int id,std::shared_ptr<AnimControl>& out) const;          // 0x5f0410

    std::shared_ptr<RScmResource> mMesh;
    CAniSkel* mSkeleton=nullptr;
    VTransform mTransform{{1,0,0,0},{}};
    float mScale=1,mBoundingRadius=0;                                          // +0x28, +0x2c
    std::vector<CAniPoseBone> mBones;
    AnimControls mControls,mUserControls;
    std::vector<SAnimInterp> mInterp;
    std::vector<SUserThreadAnim> mUserAnims;
    int mBoneCount=0;
};

void ANIPOSE_RegisterTypes();
void ANIPOSE_RegisterReflection();
} // namespace Moho
