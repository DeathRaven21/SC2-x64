#pragma once
#include "AniLua.h"
#include "BuilderArm.h"
#include "TransformReflect.h"

namespace Moho {
class CSlaveManipulator final : public IAniManipulator {                       // 0x136c578
public:
    CSlaveManipulator()=default;                                              // 0x722dd0
    CSlaveManipulator(CAniActor&,Sim&,int destination,int source);            // 0x722e60
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                     // 0x722b60
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x722b80
    void Update() override;                                                   // 0x722f80
    static gpg::Matrix3 RelativeAxes(const gpg::Matrix3& bind,
                                     const gpg::Matrix3& source);             // 0x723bc0

    int mSource=0;                                                            // +0x80
    Quaternionf mCurrent{1,0,0,0};                                            // +0x84
    float mMaxRate=0;                                                         // +0x94
};

class SlaveLuaBindings {
public:
    explicit SlaveLuaBindings(LuaInitGroups&);
private:
    CScrLuaClassBinder mClass;
    CScrLuaBaseClassSpec mBase;
    CScrLuaBinder mCreate,mRate;
};
} // namespace Moho
