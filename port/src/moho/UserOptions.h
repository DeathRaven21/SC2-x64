#pragma once
#include "LuaObject.h"
#include <string>

namespace Moho {
// Profile operations use the supplied UI state. The Lua module owns its
// current profile and decides whether a first profile needs to be made.
int GetUserOptionInteger(lua_State*,const char* key);                         // 0xac6ca0
float GetUserOptionNumber(lua_State*,const char* key);                        // 0xac6e50
std::string GetUserOptionString(lua_State*,const char* key);                  // 0xac7010
bool GetUserOption(lua_State*,const char* key);                               // 0xac7200
void ApplyUserOptions(lua_State*);                                           // 0xac73b0
void SetCustomOptionData(const char* key,const LuaObject&,const LuaObject&); // 0xac7540
void EnsureUserProfile(lua_State*,const char* name);                         // 0xac7740
LuaObject CurrentUserProfile(lua_State*);
std::string GetUserProfileName(lua_State*);                                  // 0xac7a30
} // namespace Moho
