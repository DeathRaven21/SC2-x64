#pragma once
#include <optional>
#include <string>

namespace Moho {
class LuaObject;
namespace ui {
std::optional<std::string> HudOrderValue(const LuaObject& order,const char* field);
bool HudReticle(const LuaObject& orders,unsigned caps,const std::string& name); // 0xbcb8a0
} // namespace ui
} // namespace Moho
