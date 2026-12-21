#pragma once
#include "LuaObject.h"
#include "gpg/Stream.h"

namespace Moho {

// Tables are copied recursively, including between roots. Unsupported
// cross-state values have no backing VM. Lua nil is a referenced value.
LuaObject LuaCopyObject(const LuaObject&,lua_State* target);                    // 0x509670

// Compact values for messages. This format has no type names, object
// identifiers or metatables. Unsupported values emit nil and return false.
int LuaPeekByte(gpg::Stream&);                                                 // 0x509930
bool LuaWriteObject(const LuaObject&,gpg::Stream&);                             // 0x509cb0
LuaObject LuaReadObject(gpg::Stream&,lua_State*);                              // 0x509990
std::string LuaEncode(const LuaObject&);                                       // 0x509eb0
LuaObject LuaDecode(const std::string&,lua_State*);                            // 0x50a060

} // namespace Moho
