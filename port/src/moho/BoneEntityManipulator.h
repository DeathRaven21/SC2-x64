#pragma once
#include "AniLua.h"
#include "BuilderArm.h"

namespace Moho {
class Entity;
class CBoneEntityManipulator final : public IAniManipulator {                // 0x136ad48
public:
    CBoneEntityManipulator()=default;                                        // 0x70b840
    CBoneEntityManipulator(Unit&,int bone,Entity*,int targetBone,bool flag);  // 0x70b8a0
    gpg::RType* GetClass() const override;                                    // 0x70b800
    gpg::RRef GetDerivedObjectRef() override;                                 // 0x70b820
    static void RegisterReflection();
    void Update() override;                                                   // 0x70bbe0
    void SetPivot(gpg::Vector3);                                              // 0x70bb10
    void CenterPivot();                                                       // 0x70bb30

    ScopedWeakPtr<Unit> mUnit;                                                // +0x80
    ScopedWeakPtr<Entity> mTarget;                                            // +0x88
    int mTargetBone=0;                                                        // +0x90
    gpg::Vector3 mPivot{};                                                    // +0x94
};

class BoneEntityLuaBindings {
public:
    explicit BoneEntityLuaBindings(LuaInitGroups&);
    static const LuaBinding pivot,attach;
private:
    CScrLuaClassBinder mClass;
    CScrLuaBaseClassSpec mBase;
    CScrLuaBinder mPivot,mAttach;
};
} // namespace Moho
