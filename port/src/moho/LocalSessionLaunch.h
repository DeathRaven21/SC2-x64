#pragma once
#include "SessionLaunch.h"

namespace Moho {
class LuaObject;
std::unique_ptr<SessionLaunch> CreateLocalSessionLaunch(const LuaObject& setup); // 0xa823f0
}
