#include "LuaFactory.h"
#include "gpg/Str.h"
#include <algorithm>
#include <atomic>
#include <new>
extern "C" {
#include <lua.h>
#include <lstate.h>
}

namespace Moho {
namespace {
struct StackGuard {
    lua_State* state;
    int top;
    explicit StackGuard(lua_State* s) : state(s),top(lua_gettop(s)) {}
    ~StackGuard() { lua_settop(state,top); }
};

char userDataTypes;
constexpr unsigned lastSaveSlot=static_cast<unsigned>(LuaSaveSlot::SkirmishBase);
std::atomic<int> liveIndex[lastSaveSlot+1]{};

int Finalize(lua_State* state) {                                               // 0x5090b0
    // This function is reachable through the metatable. Only inspect a
    // complete, registered userdata object and destroy it at most once.
    if (lua_type(state,-1)!=LUA_TUSERDATA || lua_objlen(state,-1)<sizeof(gpg::RType*)) return 0;
    auto** header=static_cast<gpg::RType**>(lua_touserdata(state,-1));
    auto* type=*header;
    const auto& types=gpg::RTYPE_GetList();
    if (!type || std::find(types.begin(),types.end(),type)==types.end() ||
        lua_objlen(state,-1)!=sizeof(type)+type->mSize) return 0;
    *header=nullptr;
    if (type->mFuncs[5]) reinterpret_cast<void (*)(void*)>(type->mFuncs[5])(header+1);
    return 0;
}
} // namespace

bool LuaHasUserDataType(lua_State* state,gpg::RType* type) {
    StackGuard guard(state);
    lua_pushlightuserdata(state,&userDataTypes);
    lua_rawget(state,LUA_REGISTRYINDEX);
    if (!lua_istable(state,-1)) return false;
    lua_pushlightuserdata(state,type);
    lua_rawget(state,-2);
    return lua_toboolean(state,-1)!=0;
}

void LuaRegisterUserDataType(lua_State* state,gpg::RType* type) {
    StackGuard guard(state);
    lua_pushlightuserdata(state,&userDataTypes);
    lua_rawget(state,LUA_REGISTRYINDEX);
    if (!lua_istable(state,-1)) {
        lua_pop(state,1);
        lua_newtable(state);
        lua_pushlightuserdata(state,&userDataTypes);
        lua_pushvalue(state,-2);
        lua_rawset(state,LUA_REGISTRYINDEX);
    }
    lua_pushlightuserdata(state,type);
    lua_pushboolean(state,1);
    lua_rawset(state,-3);
}

LuaFactory::LuaFactory() {
    static std::atomic<int> next{0};                                         // 0x18ca4c4
    mIndex=++next;
}

LuaFactory::LuaFactory(LuaSaveSlot slot) : LuaFactory() {
    liveIndex[static_cast<unsigned>(slot)]=mIndex;
}

LuaObject LuaFactory::SaveCache(const LuaObject& live) {
    auto* L=live.State();
    if (!L) throw LuaRuntimeError("missing factory cache");
    StackGuard restore(L);
    if (!live.Push() || !lua_istable(L,-1)) throw LuaRuntimeError("invalid factory cache");
    // Keep the actual prototype tables. Other archived objects already
    // refer to them. Only their keys in the outer lookup table change.
    lua_createtable(L,lastSaveSlot,0);
    bool mapped=false;
    for (unsigned slot=1;slot<=lastSaveSlot;++slot) {
        int index=liveIndex[slot];
        if (!index) continue;
        lua_rawgeti(L,-2,index);
        if (lua_isnil(L,-1)) lua_pop(L,1);
        else {
            lua_rawseti(L,-2,slot);
            mapped=true;
        }
    }
    return mapped ? LuaObject(L,-1) : live;
}

LuaObject LuaFactory::Get(lua_State* state) const {                            // 0x500cb0
    StackGuard restore(state);
    lua_pushliteral(state,"__factory_objects");
    lua_rawget(state,LUA_GLOBALSINDEX);
    if (lua_isnil(state,-1)) {
        lua_pop(state,1);
        lua_newtable(state);
        lua_pushvalue(state,-1);
        lua_setglobal(state,"__factory_objects");
    }
    if (!lua_istable(state,-1)) throw LuaRuntimeError("invalid __factory_objects table");
    lua_rawgeti(state,-1,mIndex);
    if (!lua_isnil(state,-1)) return LuaObject(state,-1);
    lua_pop(state,1);
    const int table=lua_gettop(state);
    auto value=Create(state);
    if (!value.State() || G(value.State())!=G(state) || !value.Push())
        throw LuaRuntimeError("invalid Lua factory result");
    if (value.State()!=state) lua_xmove(value.State(),state,1);
    lua_rawseti(state,table,mIndex);
    lua_remove(state,table);
    restore.top=lua_gettop(state); // preserve the factory's own stack effects
    return value;
}

LuaObject LuaRefMetatable(lua_State* state) {                                  // 0x5090f0
    StackGuard restore(state);
    lua_newtable(state);
    lua_pushvalue(state,-1);
    lua_setfield(state,-2,"__index");
    lua_getfield(state,LUA_REGISTRYINDEX,"__reftype_gc");
    const bool first=lua_isnil(state,-1);
    if (first) {
        lua_pop(state,1);
        lua_pushcfunction(state,Finalize);
        lua_pushvalue(state,-1);
        lua_setfield(state,LUA_REGISTRYINDEX,"__reftype_gc");
    }
    lua_setfield(state,-2,"__gc");
    LuaObject result(state,-1);
    if (first) {
        // The first registry miss at 0x509164 originally leaves its nil
        // below the new closure. The epilogue pops only the closure.
        lua_pushnil(state);
        lua_replace(state,-2);
        ++restore.top;
    }
    return result;
}

LuaObject::Storage LuaPushDefault(lua_State* state,gpg::RType* type) {          // 0x509240
    if (!type || type->mSize<0) throw LuaRuntimeError("invalid reflected type");
    using Construct=gpg::RRef* (*)(gpg::RRef*,void*);
    auto construct=reinterpret_cast<Construct>(type->mFuncs[3]);
    if (!construct)
        throw LuaRuntimeError(gpg::STR_Printf("type %s is not default constructible",type->GetName()));
    auto** header=static_cast<gpg::RType**>(lua_newuserdata(state,sizeof(type)+type->mSize));
    *header=type;
    gpg::RRef ref;
    try {
        construct(&ref,header+1);
    } catch (...) {
        lua_pop(state,1);                                                     // 0x5092b9
        throw;
    }
    LuaRegisterUserDataType(state,type);
    return {header+1,header};
}

LuaObject::Storage LuaPushCopy(lua_State* state,gpg::RRef source) {
    auto* type = source.mType;
    if (!type) throw LuaRuntimeError("unregistered reflected type");
    if (type->mSize<0) throw LuaRuntimeError("invalid reflected type");
    using Copy = gpg::RRef* (*)(gpg::RRef*, void*, gpg::RRef*);
    auto construct = reinterpret_cast<Copy>(type->mFuncs[4]);
    if (!construct)
        throw LuaRuntimeError(std::string("type ") + type->GetName() + " is not copy constructible");

    // 0x5092d0 places the type header immediately before the copied slot.
    auto* data = lua_newuserdata(state, sizeof(type) + type->mSize);
    auto** header = ::new (data) gpg::RType*(type);
    gpg::RRef out;
    try {
        construct(&out, header + 1, &source);
    } catch (...) {
        lua_pop(state,1);                                                     // 0x50934f
        throw;
    }
    LuaRegisterUserDataType(state,type);
    return {header + 1, header};
}
} // namespace Moho
