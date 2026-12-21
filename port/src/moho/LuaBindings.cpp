#include "LuaBindings.h"
#include "gpg/LuaNumbers.h"
#include <cstring>
#include <climits>
extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

namespace Moho {

void RegisterLuaBindings(lua_State* state,const LuaBinding* entries,unsigned count,void* context) {
    for (unsigned i=0;i<count;++i) {
        lua_pushlightuserdata(state,context);
        lua_pushcclosure(state,entries[i].callback,1);
        lua_setglobal(state,entries[i].name);
    }
}

void* LuaBindingContext(lua_State* state) {
    return lua_touserdata(state,lua_upvalueindex(1));
}

unsigned LuaLength(lua_State* state,int index) {
    LuaArgument arg(state,index);
    if (!arg.IsPresent()) return 0;
    if (arg.IsNumber()) {
        // 0xecb9d0 formats into a temporary buffer. Stock lua_objlen
        // instead converts the original numeric slot into a string.
        char buffer[32];
        sc2_lua_format(buffer,arg.ToNumber());
        return unsigned(std::strlen(buffer));
    }
    const auto size=unsigned(lua_objlen(state,index));
    // 0xed0070 requests 11 extra bytes, with 12 more for the GC header.
    // 0xecb9d0 reports the four-byte-aligned allocation minus those 23
    // bytes. This is a Lua-visible length, never a native storage bound.
    if (arg.Type()==LUA_TUSERDATA) return ((size+2u)&~3u)+1u;
    return size;
}

LuaArgument LuaArgument::RawGetI(int key) const {
    if (Type()!=LUA_TTABLE) return {mState,0};
    lua_rawgeti(mState,mIndex,key);
    return {mState,lua_gettop(mState)};
}

bool LuaArgument::IsPresent() const { // 0x41af80
    if (!mState || !mIndex) return false;
    if (mIndex>0) return mIndex<=lua_gettop(mState);
    if (mIndex>LUA_REGISTRYINDEX) return mIndex>=-lua_gettop(mState);
    if (mIndex==LUA_REGISTRYINDEX || mIndex==LUA_GLOBALSINDEX) return true;

    // LuaPlus expects a C closure for environment and upvalue lookups.
    // Avoid indexing the host's base frame or walking past the last upvalue.
    lua_Debug frame{};
    if (!lua_getstack(mState,0,&frame) || !lua_getinfo(mState,"Su",&frame) ||
        !frame.what || frame.what[0]!='C') return false;
    return mIndex==LUA_ENVIRONINDEX || mIndex>=lua_upvalueindex(frame.nups);
}
int LuaArgument::Type() const {
    return IsPresent() ? lua_type(mState,mIndex) : LUA_TNONE;
}
bool LuaArgument::IsBoolean() const { return Type()==LUA_TBOOLEAN; }
bool LuaArgument::IsNumber() const { return Type()==LUA_TNUMBER; }
lua_State* LuaArgument::Thread() const {
    return Type()==LUA_TTHREAD ? lua_tothread(mState,mIndex) : nullptr;
}
bool LuaArgument::IsNil() const { // 0x41ae60, 0x41ae90
    return IsPresent() && lua_isnil(mState,mIndex);
}
bool LuaArgument::ToBoolean() const { // 0x41adc0, 0x41ae00
    return IsPresent() && lua_toboolean(mState,mIndex)!=0;
}
float LuaArgument::ToNumber() const { // 0x41ff90
    // The game-configured VM uses 0xed5650 for all numeric coercions.
    return IsPresent() ? lua_tonumber(mState,mIndex) : 0.f;
}
int LuaArgument::ToInteger() const { // 0x41ffc0
    const float value=ToNumber();
    return value>=-0x1p31f && value<0x1p31f ? int(value) : INT_MIN;
}
const char* LuaArgument::ToString() const { // 0x41b060, 0x41b0e0
    // Conversion interns and replaces the numeric source slot (0xecabd0).
    return IsPresent() ? lua_tostring(mState,mIndex) : nullptr;
}

LuaStack::LuaStack(lua_State* state) : mState(state),mInitialTop(lua_gettop(state)) {} // 0x41f690
int LuaStack::Top() const { return lua_gettop(mState); } // 0x41f670, 0x41f680
bool LuaStack::SetTop(int top) { // 0x41aed0
    const int size=Top();
    if (top < -size-1 || (top>size && !lua_checkstack(mState,top-size))) return false;
    lua_settop(mState,top);
    return true;
}

bool LuaStack::Insert(int index) {
    if (!mState || index==0 || index<=LUA_REGISTRYINDEX) return false;
    int n=lua_gettop(mState);
    if (index>n || index< -n) return false;
    lua_insert(mState,index);
    return true;
}
LuaArgument LuaStack::PushBoolean(bool value) { // 0x41fe60, 0x41fe80, 0x41fed0
    lua_pushboolean(mState,value);
    return TopArgument(); // 0x41feb0
}
LuaArgument LuaStack::PushReference(const LuaReference& ref) { // 0x41ff10, 0x41ff50
    if (ref.State()!=mState || !ref.Push()) return (*this)[0];
    return TopArgument();
}

LuaReference::LuaReference(lua_State* state,int index) {
    if (!LuaArgument(state,index).IsPresent()) return;
    lua_pushvalue(state,index);
    mReference=luaL_ref(state,LUA_REGISTRYINDEX);
    mState=state;
}
bool LuaReference::Push() const {
    if (!mState) return false;
    if (mReference==LUA_REFNIL) lua_pushnil(mState);
    else lua_rawgeti(mState,LUA_REGISTRYINDEX,mReference);
    return true;
}
void LuaReference::Release() { // 0x41f6d0, 0x41f710
    if (mState) {
        luaL_unref(mState,LUA_REGISTRYINDEX,mReference);
        mState=nullptr;
        mReference=LUA_NOREF;
    }
}

} // namespace Moho
