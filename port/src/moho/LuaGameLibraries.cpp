#include "LuaGameLibraries.h"
#include "DiskLua.h"
#include "DoScript.h"
#include "LuaLog.h"
#include "LuaUtility.h"
#include "SoundLua.h"
#include <cstdint>
extern "C" {
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#include <ltable.h>
}

namespace Moho {
namespace {
std::int32_t Integer(lua_State* L,int slot) {                                 // 0xed1500
    lua_Number v=lua_tonumber(L,slot);
    if (!v && !lua_isnumber(L,slot)) luaL_typerror(L,slot,"integer");
    // The game narrows the x87 conversion to the low 32 bits.
    if (!(v>=-0x1p63f && v<0x1p63f)) return 0;
    return std::int32_t(std::int64_t(v));
}

enum class Op { And,Or,Xor,Left,Right };
template<Op op> int Bit(lua_State* L) {
    constexpr const char* names[]={"and","or","xor","lshift","rshift"};
    if (lua_gettop(L)!=2)
        return luaL_error(L,"two arguments expected for bitlib.%s, got %d",names[int(op)],lua_gettop(L));
    auto first=Integer(L,1);
    auto second=Integer(L,2);
    if constexpr (op==Op::Left || op==Op::Right)
        if (second<0) return luaL_argerror(L,2,"cannot shift by negative number");
    std::uint32_t x=first,y=second,out=0,shift=y&31;
    if constexpr (op==Op::And) out=x&y;                                     // 0xee5820
    if constexpr (op==Op::Or) out=x|y;                                      // 0xee58b0
    if constexpr (op==Op::Xor) out=x^y;                                     // 0xee5940
    if constexpr (op==Op::Left) out=x<<shift;                               // 0xee59d0
    if constexpr (op==Op::Right) out=first<0 ? ~(~x>>shift):x>>shift;        // 0xee5a70, SAR
    lua_settop(L,0);
    lua_pushnumber(L,lua_Number(std::int32_t(out)));
    return 1;
}
const luaL_Reg bits[]={
    {"band",Bit<Op::And>},{"bor",Bit<Op::Or>},{"bxor",Bit<Op::Xor>},
    {"lshift",Bit<Op::Left>},{"rshift",Bit<Op::Right>},{nullptr,nullptr}
};

Table* CheckedTable(lua_State* L,int slot) {
    luaL_checktype(L,slot,LUA_TTABLE);
    return static_cast<Table*>(const_cast<void*>(lua_topointer(L,slot)));
}
int Create(lua_State* L) {                                                   // 0xee87d0
    int array=Integer(L,1),hash=Integer(L,2);
    if (array<0 || hash<0) return luaL_error(L,"invalid table size");
    lua_createtable(L,array,hash);
    return 1;
}
int ResizeAndClear(lua_State* L) {                                           // 0xee8630
    auto* dest=CheckedTable(L,1);
    auto* source=CheckedTable(L,2);
    luaH_sc2resizeandclear(L,dest,source);
    return 0;
}
int Clear(lua_State* L) {                                                    // 0xee8680
    luaH_sc2clear(CheckedTable(L,1));
    return 0;
}
int Empty(lua_State* L) {                                                    // 0xee86c0
    luaL_checktype(L,1,LUA_TTABLE);
    lua_pushnil(L);
    bool empty=lua_next(L,1)==0;
    lua_settop(L,0);
    lua_pushboolean(L,empty);
    return 1;
}
const luaL_Reg tables[]={
    {"create",Create},{"resizeandclear",ResizeAndClear},{"clear",Clear},{"empty",Empty},
    {nullptr,nullptr}
};
} // namespace

void RegisterGameLibraries(lua_State* L) {
    int top=lua_gettop(L);
    luaL_register(L,"bitlib",bits);                                           // 0xee5b10
    lua_getglobal(L,"table");
    luaL_register(L,nullptr,tables);
    lua_pushcfunction(L,luaopen_debug);
    lua_pushliteral(L,"debug");
    lua_call(L,1,1);
    // Data states never enter the library's interactive console.
    lua_pushnil(L);
    lua_setfield(L,-2,"debug");
    lua_settop(L,top);
}

void RegisterGameDataBindings(lua_State* L) {
    RegisterGameLibraries(L);
    RegisterLuaLog(L);
    RegisterLuaUtilities(L);
    DISK_RegisterLua(L);
    RegisterDoScript(L);
    // Blueprint audio fields may contain a nested Sound { Bank, Cue }.
    RegisterLuaBindings(L,&SoundLuaBindings::entries[0],1,nullptr);
    RegisterLuaBindings(L,&SoundLuaBindings::entries[2],1,nullptr);
}
} // namespace Moho
