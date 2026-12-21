#pragma once
#include "Broadcaster.h"

struct lua_State;

namespace Moho {
class UserUnit;

// The UI view has a single listener list (+0x18) for both kinds of health
// change. Its game script receives only the decrease notification.
void UserUnitDamaged(UserUnit&,lua_State*,Broadcaster<UserUnit*>*);           // 0xab7d30
void UserUnitHealed(UserUnit&,Broadcaster<UserUnit*>*);                      // 0xab7eb0
} // namespace Moho
