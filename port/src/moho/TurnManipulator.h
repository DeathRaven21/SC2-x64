#pragma once
#include "AniLua.h"
#include "BuilderArm.h"
#include "TransformReflect.h"

namespace Moho {
class CTurnManipulator final : public IAniManipulator {                        // 0x136cc28
public:
    CTurnManipulator()=default;                                               // 0x728c90
    CTurnManipulator(Unit&,int bone,bool invert);                               // 0x728d80
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                     // 0x728a30
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x728a50
    void Update() override;                                                   // 0x729000
    void TurnTo(gpg::Vector3 destination);                                     // 0x7290f0

    ScopedWeakPtr<Unit> mUnit;                                                // +0x80
    int mBone=0;                                                              // +0x88
    float mTurnSpeed=.25f,mAngle=0;                                            // +0x8c,+0x90
    bool mInvert=false;                                                       // +0x94
    gpg::Vector3 mMinimum{},mMaximum{};                                         // +0x98,+0xa4
    Quaternionf mCurrent{1,0,0,0};                                            // +0xb0
};

class TurnLuaBindings {
public:
    explicit TurnLuaBindings(LuaInitGroups&);
private:
    CScrLuaClassBinder mClass;
    CScrLuaBaseClassSpec mBase;
    CScrLuaBinder mCreate,mSpeed,mParams;
};
} // namespace Moho
