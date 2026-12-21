#pragma once
#include "BuilderArm.h"
#include "UnitWeapon.h"
#include "TransformReflect.h"

namespace Moho {
class LuaMetatableFactory;
struct RProjectileBlueprintPhysics;
LuaMetatableFactory& AimMethods();                                              // 0x1577d34

class CAimManipulator : public IAniManipulator {                               // 0x136abb0,0x136abc0
public:
    CAimManipulator()=default;                                                 // 0x706f20
    CAimManipulator(UnitWeapon&,Sim&,const char* label,int yaw,int pitch,int aim); // 0x707050
    ~CAimManipulator() override;                                               // 0x707440
    static LuaObject Prototype(lua_State*);                                     // 0x70a330
    static void RegisterTypes();                                               // 0x706d10
    gpg::RType* GetClass() const override;                                     // 0x706c40
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x706c60
    void SetAngles(float yaw,float pitch) { mYaw=yaw;mPitch=pitch; }           // 0x706cd0
    void SetHeadingOffset(float degrees);                                      // 0x706cf0
    void SetLimits(float yawMin,float yawMax,float yawStep,
                   float pitchMin,float pitchMax,float pitchStep);             // 0x707a10
    void Update() override;                                                    // 0x707b10
    bool Track(const gpg::Vector3& direction,unsigned flags);                   // 0x707510
    gpg::Vector3 AimDirection(const CAiTarget&,float& speed) const;             // 0x708670

    inline static bool debugBallistics=false,debugAim=false,useAltBallistics=true;
    ScopedWeakPtr<Unit> mUnit;
    ScopedWeakPtr<UnitWeapon> mWeapon;
    std::string mLabel;
    const RWeaponBlueprint* mBlueprint=nullptr;
    const RProjectileBlueprintPhysics* mPhysics=nullptr;
    bool mAimEnabled=false,mFrozen=false;
    float mYaw=0,mPitch=0;
    int mAimBone=0;
    bool mTracking=false;
    float mYawCenter=0,mYawRange=0,mYawStep=0;
    float mPitchCenter=0,mPitchRange=0,mPitchStep=0;
    bool mReady=false;
    int mResetPoseTime=0,mResetPoseTimer=0;
    Quaternionf mYawRotation{1,0,0,0},mPitchRotation{1,0,0,0};
    float mHeadingOffset=0;
private:
    unsigned Turn(CAniPoseBone&,gpg::Vector3,float center,float range,float step,
                  float tolerance,unsigned flags);                             // 0x7076a0
    void ApplyYaw(bool);                                                       // 0x708000
    void ApplyPitch(bool);                                                     // 0x708080
    void Invalidate(UnitWeapon&);
};
} // namespace Moho
