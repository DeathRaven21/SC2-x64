#pragma once
#include "Console.h"

namespace Moho {

class LuaObject;
extern const LuaBinding LuaUtilityBindings[7];
void RegisterLuaUtilities(lua_State*);
LuaReference LuaImport(lua_State*,const char* name);                            // 0x50a1a0
LuaObject LuaImportedField(lua_State*,const char* path,const char* name);
bool LuaImportedPredicate(lua_State*,const char* path,const char* name);        // 0x881520
bool LuaResourceExists(const char* name);                                       // 0x50a2b0
std::string GetVersion();                                                       // 0x50aad0

class VersionCommand {
public:
    explicit VersionCommand(Console&);                                         // 0x10668a0
private:
    CConFunc mCommand;
};

} // namespace Moho
