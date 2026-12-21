#pragma once
#include "LuaBinder.h"
#include <array>
#include <memory>
#include <vector>

namespace Moho {
LuaMetatableFactory& AniManipulatorMethods();                                 // 0x1577ce4
LuaMetatableFactory& BuilderArmMethods();                                     // 0x1577cdc
class CAniActor;
int LookupBone(const CAniActor&,const char*);                                 // 0x712a10
int LookupBone(const CAniActor&,LuaArgument);                                 // 0x712a30

class AniLuaBindings {
public:
    explicit AniLuaBindings(LuaInitGroups&);
    static const std::array<LuaBinding,8> entries;
private:
    std::vector<std::unique_ptr<CScrLuaInitForm>> mForms;
};
} // namespace Moho
