#pragma once
#include "AniLua.h"
#include "BuilderArm.h"
#include "TransformReflect.h"

namespace Moho {
class CThrustManipulator final : public IAniManipulator {                      // 0x136ca9c
public:
    CThrustManipulator()=default;                                              // 0x727280
    CThrustManipulator(Unit&,const char* label,int bone);                       // 0x727340
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                      // 0x727020
    gpg::RRef GetDerivedObjectRef() override;                                   // 0x727040
    void Update() override;                                                    // 0x7276b0

    ScopedWeakPtr<Unit> mUnit;                                                 // +0x80
    std::string mLabel;
    int mBone=0;
    bool mUnknownA8=false;
    gpg::Vector3 mMinimum{-100,-100,-100},mMaximum{100,100,100};
    float mTurnForceMult=1,mTurnSpeed=.3f;
    gpg::Vector3 mForward{};                                                   // +0xcc
    Quaternionf mCurrent{1,0,0,0};
};

class ThrustLuaBindings {
public:
    explicit ThrustLuaBindings(LuaInitGroups&);
private:
    CScrLuaClassBinder mClass;
    CScrLuaBaseClassSpec mBase;
    CScrLuaBinder mCreate,mParams;
};
} // namespace Moho
