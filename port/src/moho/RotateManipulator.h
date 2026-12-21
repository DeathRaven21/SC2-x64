#pragma once
#include "AniLua.h"
#include "BuilderArm.h"

namespace Moho {
class CRotateManipulator final : public IAniManipulator {                       // 0x136c358
public:
    CRotateManipulator()=default;                                              // 0x720930
    CRotateManipulator(CAniActor&,Sim&,int bone,gpg::Vector3 axis);             // 0x7209e0
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                      // 0x7206c0
    gpg::RRef GetDerivedObjectRef() override;                                   // 0x7206e0
    void Update() override;                                                    // 0x720b60
    void SetGoal(float degrees);                                               // 0x720ec0
    void SetSpeed(float degreesPerSecond);                                     // 0x720f10
    void SetTargetSpeed(float degreesPerSecond);                               // 0x720f30
    void SetAccel(float degreesPerSecondSquared);                              // 0x720f70
    void SetFollowBone(int bone) { mFollowBone=bone;mHasGoal=true; }           // 0x720f90
    bool SetCurrentAngle(float radians);                                       // 0x720fb0

    bool mHasGoal=false,mSpinDown=false;
    gpg::Vector3 mAxis{};
    float mAngle=0,mGoal=0,mSpeed=0,mTargetSpeed=0,mAccel=0;
    int mFollowBone=-1;
};

class RotateLuaBindings {
public:
    explicit RotateLuaBindings(LuaInitGroups&);
private:
    CScrLuaClassBinder mClass;
    CScrLuaBaseClassSpec mBase;
    std::array<std::unique_ptr<CScrLuaBinder>,11> mMethods;
};
} // namespace Moho
