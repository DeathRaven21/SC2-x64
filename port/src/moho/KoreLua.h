#pragma once
struct lua_State;

namespace Moho::Kore {

// The library opener consumes its arguments. Registration preserves the
// caller's stack, including on repeated registration in a script state.
int OpenSerialization(lua_State*);                                             // 0xee8360
void RegisterSerialization(lua_State*);
int SerializeToString(lua_State*);                                             // 0x4dd050
int SerializeFromString(lua_State*);                                           // 0x4dd450

} // namespace Moho::Kore
