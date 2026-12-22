#pragma once
#include "LuaObject.h"

namespace Moho {
bool LuaPathNumber(const char*,float&);                                       // 0xecd340
LuaObject LuaRawIndex(const LuaObject&,int index);                            // 0x50e1c0
LuaObject LuaGetByName(LuaObject,const char* path);                           // 0xecd3b0
} // namespace Moho
