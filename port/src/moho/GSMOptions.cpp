#include "GSMOptions.h"
extern "C" {
#include <lua.h>
}

namespace Moho::gsm {
LuaObject DefaultOptions(lua_State* state) {
    lua_newtable(state);
    auto number=[&](const char* key,lua_Number value) {
        lua_pushnumber(state,value);
        lua_setfield(state,-2,key);
    };
    auto text=[&](const char* key,const char* value) {
        lua_pushstring(state,value);
        lua_setfield(state,-2,key);
    };
    number("InitialEnergy",1000);
    number("InitialMass",1000);
    number("InitialResearch",5);
    number("Difficulty",3);
    number("UnitCap",500);
    text("PreBuiltUnits","Off");
    text("NoRushOption","Off");
    number("NoRushRadius",100);
    text("FogOfWar","explored");
    text("TeamLock","none");
    LuaObject result(state,-1);
    lua_pop(state,1);
    return result;
}

LuaObject EmptyOptions(lua_State* state) {
    lua_newtable(state);
    LuaObject result(state,-1);
    lua_pop(state,1);
    return result;
}
} // namespace Moho::gsm
