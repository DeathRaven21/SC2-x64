#pragma once
#include <string>

struct lua_State;
namespace gpg { struct RRef; }

namespace Moho {

std::string LuaQuoteString(const char* text);                                  // 0x509380
// ref must refer to a registered enumeration. A bad input raises a Lua
// error including the type's list of names, leaving the value unchanged.
void LuaSetEnum(lua_State*,const gpg::RRef& ref,const char* text);              // 0x5094e0
std::string LuaTraceback(lua_State*);                                           // 0x50a2e0
void LogLuaTraceback(lua_State*);                                               // 0x50a340

} // namespace Moho
