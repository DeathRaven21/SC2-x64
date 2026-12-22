#include "UserDumpLua.h"
extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

namespace Moho {
namespace {
UserDumpLua& Host(lua_State* L) {
    return *static_cast<UserDumpLua*>(LuaBindingContext(L));
}
// The original returns one stack value without pushing a result. This
// preserves an extra argument supplied by the caller, even on open failure.
int OpenDumpFileForWrite(lua_State* L) {                                      // 0xacca50
    Host(L).Open(luaL_checkstring(L,1));
    return 1;
}
int DumpPrefsToConsole(lua_State* L) {                                        // 0xaccab0
    Host(L).prefs.Log();
    return 0;
}
int WriteToDumpFile(lua_State* L) {                                           // 0xaccba0
    Host(L).Write(luaL_checkstring(L,1));
    return 1;
}
int CloseFile(lua_State* L) {                                                 // 0xacccd0
    return Host(L).Close()?1:0;
}
} // namespace

void UserDumpLua::Open(const char* name) {
    if (stream || !open) return;
    stream=open(name);
    if (stream && !*stream) stream.reset();
}
void UserDumpLua::Write(const char* data) {
    if (stream) *stream<<data<<std::endl;
}
bool UserDumpLua::Close() {
    if (!stream) return false;
    stream.reset();
    return true;
}

const LuaBinding UserDumpLua::bindings[4]={
    {"OpenDumpFileForWrite"," OpenDumpFileForWrite( filename )",OpenDumpFileForWrite},
    {"DumpPrefsToConsole"," OpenDumpFileForWrite( filename )",DumpPrefsToConsole},
    {"WriteToDumpFile"," WriteToDumpFile( data )",WriteToDumpFile},
    {"CloseFile"," CloseDumpFile( )",CloseFile}
};
UserDumpBindings::UserDumpBindings(LuaInitGroups& groups,UserDumpLua& host) {
    for (std::size_t i=0;i<forms.size();++i)
        forms[i].emplace(groups.user,UserDumpLua::bindings[i],"<global>",nullptr,&host);
}
void UserDumpLua::Register(lua_State* L) { RegisterLuaBindings(L,bindings,4,this); }
} // namespace Moho
