#pragma once
#include "AniLua.h"
#include "BuilderArm.h"
#include <limits>

namespace Moho {
class CSlideManipulator final : public IAniManipulator {                       // 0x136c7b4
public:
    CSlideManipulator()=default;                                              // 0x724070
    CSlideManipulator(CAniActor&,Sim&,int bone);                               // 0x724120
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                     // 0x723e10
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x723e30
    void Update() override;                                                   // 0x724340
    bool ShouldDecelerate() const;                                            // 0x724290
    void SetGoal(gpg::Vector3);                                               // 0x724520
    void SetSpeed(float);                                                     // 0x7245b0
    void SetAcceleration(float);                                              // 0x724610
    void SetDeceleration(float);                                              // 0x724630

    gpg::Vector3 mCurrent{},mGoal{};
    float mMaxSpeed=std::numeric_limits<float>::infinity(),mSpeed=0;
    float mAcceleration=0,mDeceleration=0;
    bool mWorldUnits=false;
};

class SlideLuaBindings {
public:
    explicit SlideLuaBindings(LuaInitGroups&);
private:
    CScrLuaClassBinder mClass;
    CScrLuaBaseClassSpec mBase;
    std::array<std::unique_ptr<CScrLuaBinder>,7> mMethods;
};
} // namespace Moho
