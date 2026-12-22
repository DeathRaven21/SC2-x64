#include "LuaUtility.h"
#include "LuaCallObserver.h"
#include "LuaTable.h"
#include "Disk.h"
#include "gpg/Str.h"
extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

namespace Moho {

namespace {
struct RestoreTop {
    lua_State* L;
    int top=lua_gettop(L);
    ~RestoreTop() { lua_settop(L,top); }
};
} // namespace

LuaReference LuaImport(lua_State* L,const char* name) {
    RestoreTop stack{L};
    lua_getglobal(L,"import");
    lua_pushstring(L,name);
    if (lua_pcall(L,1,1,0)) {
        // 0x50a270 returns a nil object attached to the calling state.
        lua_pop(L,1);
        lua_pushnil(L);
    }
    return LuaReference(L,-1);
}

LuaObject LuaImportedField(lua_State* L,const char* path,const char* name) {
    RestoreTop stack{L};
    auto module=LuaImport(L,path);
    if (!module.Push() || !lua_istable(L,-1)) throw LuaRuntimeError(path);
    return LuaRawField(LuaObject(L,-1),name);
}

bool LuaImportedPredicate(lua_State* L,const char* path,const char* name) {
    RestoreTop stack{L};
    auto gate=LuaImportedField(L,path,name);
    if (!gate.Push()) throw LuaRuntimeError(std::string("missing ")+name);
    if (LuaCallback(L,0,1,name)) {
        auto* reason=lua_tostring(L,-1);
        throw LuaRuntimeError(reason ? reason:std::string(name)+" failed");
    }
    return lua_toboolean(L,-1)!=0;
}

bool LuaResourceExists(const char* name) {
    auto* fs=DISK_GetFileSystem();
    return fs && name && fs->GetInfo(name);
}

std::string GetVersion() {
    // The original passes a double (1040.0) for the %i argument. The x86
    // formatter reads its low 32 bits, which are zero.
    return gpg::STR_Printf("%1.1f.%i",0.0,0);
}

VersionCommand::VersionCommand(Console& c)
    : mCommand(c,"GetVersion","Get game version",[](const ConsoleArgs&) {
          ConsolePrint("%s",GetVersion().c_str());                             // 0x50acd0
      }) {}

namespace {
int Xtoi(lua_State* L) {                                                        // 0x50a3c0, 0x50a470
    lua_pushnumber(L,static_cast<float>(gpg::STR_Xtoi(LuaArgument(L,1).ToString())));
    return 1;
}

int Itox(lua_State* L) {                                                        // 0x50a530
    const auto number=static_cast<unsigned>(LuaArgument(L,1).ToInteger());
    lua_pushstring(L,gpg::STR_Printf("%X",number).c_str());
    return 1;
}

int Utf8Len(lua_State* L) {                                                     // 0x50a660
    lua_pushnumber(L,static_cast<float>(gpg::STR_Utf8Len(luaL_checkstring(L,1))));
    return 1;
}

int Utf8SubString(lua_State* L) {                                               // 0x50a720
    int count=LuaArgument(L,3).ToInteger();
    int start=LuaArgument(L,2).ToInteger();
    auto* text=luaL_checkstring(L,1);
    auto result=gpg::STR_Utf8SubString(text,int(unsigned(start)-1),count);
    lua_pushstring(L,result.c_str());
    return 1;
}

int GetTokens(lua_State* L) {                                                   // 0x50a890
    auto* text=luaL_checkstring(L,1);
    auto* delimiters=luaL_checkstring(L,2);
    std::vector<std::string> tokens;
    gpg::STR_GetTokens(text,delimiters,&tokens);
    lua_createtable(L,int(tokens.size()),0);
    int index=0;
    for (const auto& token:tokens) {
        lua_pushstring(L,token.c_str());
        lua_rawseti(L,-2,index++);
    }
    return 1;
}

int Exists(lua_State* L) {                                                      // 0x50ab80
    lua_pushboolean(L,LuaResourceExists(LuaArgument(L,1).ToString()));
    return 1;
}

int Version(lua_State* L) {                                                     // 0x50ac50
    lua_pushstring(L,GetVersion().c_str());
    return 1;
}
} // namespace

const LuaBinding LuaUtilityBindings[7]={
    {"STR_xtoi","int STR_xtoi(string) - converts a hexidecimal string to an integer",Xtoi},
    {"STR_itox","string STR_itox(int) - converts an integer into a hexidecimal string",Itox},
    {"STR_Utf8Len","int STR_Utf8Len(string) - return the number of characters in a UTF-8 string",Utf8Len},
    {"STR_Utf8SubString","string STR_Utf8SubString(string, start, count) - return a substring from start to count",Utf8SubString},
    {"STR_GetTokens","table STR_GetTokens(string,delimiter)",GetTokens},
    {"exists","exists(name) -> bool -- returns true if the given resource file exists",Exists},
    {"GetVersion","GetVersion() -> string",Version}
};

void RegisterLuaUtilities(lua_State* L) {
    RegisterLuaBindings(L,LuaUtilityBindings,7,nullptr);
}

} // namespace Moho
