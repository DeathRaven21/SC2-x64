#pragma once
#include "AniLua.h"
#include "BuilderArm.h"

namespace Moho {

class CCollisionManipulator final : public IAniManipulator {                  // 0x136b198
public:
    CCollisionManipulator()=default;                                         // 0x70ec50
    CCollisionManipulator(Unit&,Sim&);                                       // 0x70ecb0
    gpg::RType* GetClass() const override;                                    // 0x70e9b0
    gpg::RRef GetDerivedObjectRef() override;                                 // 0x70e9d0
    static void RegisterReflection();
    void Update() override;                                                   // 0x70edd0
    void Enable() { mChecking=true; }                                         // 0x70e9f0
    void Disable();                                                           // 0x70ea00
    void EnableTerrainCheck(bool value) { mCheckTerrain=value; }               // 0x70ea30

    Unit* mUnit=nullptr;                                                      // +0x80, borrowed
    bool mChecking=false,mCheckTerrain=false;                                 // +0x84, +0x85
};

class CollisionLuaBindings {
public:
    explicit CollisionLuaBindings(LuaInitGroups&);
    static const std::array<LuaBinding,5> entries;
private:
    CScrLuaClassBinder mClass;
    CScrLuaBaseClassSpec mBase;
    std::array<std::unique_ptr<CScrLuaBinder>,5> mMethods;
};
} // namespace Moho
