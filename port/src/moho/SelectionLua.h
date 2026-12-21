#pragma once
#include "LuaBinder.h"

namespace Moho {
class UserOrderContext;
class UserEntity;
namespace draw {
struct SelectionPass;

void AddBlinkyBox(SelectionPass&,UserEntity*,float onTime,float offTime,float duration); // 0xa09300

// The view and selection pass outlive the functions installed in the UI VM.
class SelectionLuaBindings {
public:
    SelectionLuaBindings(LuaInitGroups&,UserOrderContext&,SelectionPass&);      // 0xa09410
private:
    UserOrderContext& orders;
    SelectionPass& pass;
    CScrLuaBinder binding;
    static int Blink(lua_State*);                                             // 0xa09470
};
} // namespace draw
} // namespace Moho
