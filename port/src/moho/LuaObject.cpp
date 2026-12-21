#include "LuaObject.h"
#include "LuaFactory.h"
extern "C" {
#include <lua.h>
#include <lstate.h>
}

namespace Moho {
namespace {
struct RestoreTop {
    lua_State* state;
    int top;
    explicit RestoreTop(lua_State* s) : state(s), top(lua_gettop(s)) {}
    ~RestoreTop() { lua_settop(state, top); } // 0x426840
};
}

bool LuaIsUserdata(lua_State* state, int index) {
    return LuaArgument(state, index).IsPresent() && lua_isuserdata(state, index);
}
void* LuaUserdata(lua_State* state, int index) {
    return LuaIsUserdata(state, index) ? lua_touserdata(state, index) : nullptr;
}
bool LuaIsFunction(lua_State* state, int index) {
    // LuaPlus tags 9 and 10 become Lua and C closures of LUA_TFUNCTION.
    return LuaArgument(state, index).IsPresent() && lua_isfunction(state, index);
}
void LuaPop(lua_State* state, int count) {
    if (count > 0 && count <= lua_gettop(state)) lua_pop(state, count);
}

LuaObject::LuaObject(lua_State* state, int index) { Assign(state, index); }

void LuaObject::Assign(lua_State* state, int index) {
    mRef.reset();
    if (!state) return;
    lua_State* root = G(state)->mainthread; // 0x426950
    if (LuaArgument(state, index).IsPresent()) lua_pushvalue(state, index);
    else lua_pushnil(state);
    if (root != state) lua_xmove(state, root, 1);
    mRef.emplace(root, -1);
    LuaPop(root, 1);
}

LuaObject::LuaObject(const LuaObject& from) { *this = from; }
LuaObject& LuaObject::operator=(const LuaObject& from) {
    if (&from != this) {
        mRef.reset();
        if (from.Push()) {
            mRef.emplace(from.State(), -1);
            LuaPop(from.State(), 1);
        }
    }
    return *this;
}
bool LuaObject::Push() const { return mRef && mRef->Push(); }
LuaArgument LuaObject::PushArgument() const {
    return Push() ? LuaArgument(State(), lua_gettop(State())) : LuaArgument(nullptr, 0);
}
LuaArgument LuaObject::PushArgument(lua_State* target) const {
    auto* root=State();
    if (!target || !root || G(target)!=G(root) || !lua_checkstack(target,1) ||
        !lua_checkstack(root,1) || !Push()) return {nullptr,0};
    if (root!=target) lua_xmove(root,target,1);
    return {target,lua_gettop(target)};
}
int LuaObject::Type() const {
    auto* L=State();
    if (!L) return LUA_TNIL;
    RestoreTop restore(L);
    return Push() ? lua_type(L,-1) : LUA_TNIL;
}
bool LuaObject::IsUserdata() const {
    if (!State()) return false;
    RestoreTop restore(State());
    return Push() && LuaIsUserdata(State(), -1);
}

void LuaObject::Call(const char* text) const {
    lua_State* state = State();
    if (!state) return;
    RestoreTop restore(state);
    Push();
    lua_pushstring(state, text);
    if (lua_pcall(state, 1, 0, 0) != 0) {
        // 0xed0e50 extracts the top string and raises lua_RuntimeError.
        const char* message = lua_tostring(state, -1);
        throw LuaRuntimeError(message ? message : "");
    }
}

// 0x424e20 requests a per-type metatable. Native registry keys use the
// RType address in place of the executable's static factory index.
static void PushCopyMetatable(lua_State* state, gpg::RType* type, LuaObject::Collector gc) {
    lua_pushlightuserdata(state, type);
    lua_rawget(state, LUA_REGISTRYINDEX);
    if (lua_istable(state, -1)) {
        if (gc == LuaObject::FinalizeCopy) return;
        lua_getfield(state, -1, "__gc");
        bool installed = lua_tocfunction(state, -1) == gc;
        lua_pop(state, 1);
        if (installed) return;
    } else {
        lua_pop(state, 1);
        lua_newtable(state);
        lua_pushvalue(state, -1);
        lua_setfield(state, -2, "__index");
    }
    lua_pushlightuserdata(state, type);
    lua_pushcclosure(state, gc, 1);
    lua_setfield(state, -2, "__gc");
    lua_pushlightuserdata(state, type);
    lua_pushvalue(state, -2);
    lua_rawset(state, LUA_REGISTRYINDEX);
}

int LuaObject::FinalizeCopy(lua_State* state) {
    auto* type = static_cast<gpg::RType*>(lua_touserdata(state, lua_upvalueindex(1)));
    if (!type || lua_type(state, 1) != LUA_TUSERDATA ||
        lua_objlen(state, 1) != sizeof(type) + type->mSize) return 0;
    auto** header = static_cast<gpg::RType**>(lua_touserdata(state, 1));
    if (*header != type) return 0;
    *header = nullptr;
    if (type->mFuncs[5]) reinterpret_cast<void (*)(void*)>(type->mFuncs[5])(header + 1);
    return 0;
}

LuaObject::Storage LuaObject::AssignRefCopy(lua_State* state, gpg::RRef source, Collector gc) {
    RestoreTop restore(state);
    auto storage = LuaPushCopy(state, source);
    PushCopyMetatable(state, source.mType, gc);
    lua_setmetatable(state, -2);
    Assign(state, -1);
    return storage;
}

} // namespace Moho
