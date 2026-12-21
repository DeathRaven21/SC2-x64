#include "LuaTable.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
bool IsType(const LuaObject& object,int type) {
    if (!object.Push()) return false;
    auto* state=object.State();
    const bool result=lua_type(state,-1)==type;
    lua_pop(state,1);
    return result;
}
} // namespace

bool LuaIsNil(const LuaObject& object) { return IsType(object,LUA_TNIL); }
bool LuaIsTable(const LuaObject& object) { return IsType(object,LUA_TTABLE); }

LuaObject LuaNil(lua_State* state) {
    return LuaObject(state,0); // index zero constructs a referenced nil
}

LuaObject LuaRawField(const LuaObject& table,const char* name) {
    auto* state=table.State();
    if (!table.Push()) return {};
    if (!lua_istable(state,-1)) {
        lua_pop(state,1);
        return {};
    }
    lua_pushstring(state,name);
    lua_rawget(state,-2); // 0x518180 bypasses __index
    LuaObject field(state,-1);
    lua_pop(state,2);
    return field;
}

LuaTableIterator::LuaTableIterator(const LuaObject& table)
    : mTable(table),mValue(LuaNil(table.State())) {
    Reset();
}

void LuaTableIterator::Reset() {
    mKey=LuaNil(mTable.State());
    ++*this;
}

LuaTableIterator& LuaTableIterator::operator++() {
    mValid=false;
    auto* state=mTable.State();
    if (!mTable.Push()) return *this;
    if (lua_istable(state,-1) && mKey.Push() && lua_next(state,-2)) {
        mKey=LuaObject(state,-2);
        mValue=LuaObject(state,-1);
        lua_pop(state,2);
        mValid=true;
    }
    lua_pop(state,1);
    return *this;
}

} // namespace Moho
