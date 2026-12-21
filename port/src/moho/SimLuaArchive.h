#pragma once
#include "LuaObject.h"

namespace gpg { class ReadArchive; class WriteArchive; }
namespace Moho {
LuaObject SimGlobals(lua_State*);                                             // 0xed2c40

// Keep the same Kore::LuaArchive session as the simulation objects.
// The destination can already contain bindings and named prototypes.
void WriteScriptPairs(gpg::WriteArchive&,const LuaObject&);                     // 0x877140
void ReadScriptPairs(gpg::ReadArchive&,const LuaObject&);                       // 0x877380
} // namespace Moho
