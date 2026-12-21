#pragma once
#include "AniLua.h"
#include "BuilderArm.h"
#include "Economy.h"

namespace Moho {
class CStorageManipulator final : public IAniManipulator {                     // 0x136c8ec
public:
    CStorageManipulator()=default;                                            // 0x726010
    CStorageManipulator(Unit&,int bone,EEconResource,
                        gpg::Vector3 minimum,gpg::Vector3 maximum);           // 0x7260b0
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                     // 0x725dc0
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x725de0
    void Update() override;                                                   // 0x726270

    Unit* mUnit=nullptr;                                                       // +0x80
    gpg::Vector3 mMinimum{},mMaximum{},mCurrent{};                            // +0x84, +0x90, +0x9c
    EEconResource mResource=ECON_ENERGY;                                      // +0xa8
};

class StorageLuaBindings {
public:
    explicit StorageLuaBindings(LuaInitGroups&);
private:
    CScrLuaClassBinder mClass;
    CScrLuaBaseClassSpec mBase;
    CScrLuaBinder mCreate;
};
} // namespace Moho
