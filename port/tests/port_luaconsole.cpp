#include "../src/moho/LuaConsole.h"
#include "../src/moho/ThreadDispatch.h"
#include "gpg/RPointerType.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

using namespace Moho;
static lua_State* L;
static int refs[3];
static int padding;
static bool closing;
static unsigned retained;
#define Check(test) do { if (!(test)) { std::fprintf(stderr, "line %d failed %s\n", __LINE__, #test); std::abort(); } } while (0)
static bool Observe(unsigned, const char*);
static int Callback(lua_State* state) {
    Check(lua_gettop(state) == 1);
    if (closing) { ++retained; return 0; }
    const int id = int(lua_tointeger(state, lua_upvalueindex(1)));
    if (!Observe(id, lua_tostring(state, 1))) {
        lua_pushstring(state, "receiver error");
        return lua_error(state);
    }
    return 0;
}
static void Setup() {
    MainThreadDispatcher().RegisterCurrentThread();
    L = luaL_newstate();
    Check(L);
    LuaConsole::Register(L);
    for (auto& entry : LuaConsole::bindings) {
        std::printf("%s <global> %s\n", entry.name, entry.help);
        lua_getglobal(L, entry.name);
        Check(lua_isfunction(L, -1));
        lua_pop(L, 1);
    }
}
static void Pad(int n) {
    padding = n;
    lua_settop(L, n);
}
static bool Subscribe(unsigned id, bool script) {
    lua_getglobal(L, LuaConsole::bindings[0].name);
    if (!id) lua_pushnumber(L, 42);
    else {
        lua_pushinteger(L, int(id));
        lua_pushcclosure(L, Callback, 1);
        if (script) {
            lua_setglobal(L, "Record");
            Check(!luaL_loadstring(L, "local f=Record; return function(text) f(text) end"));
            Check(!lua_pcall(L, 0, 1, 0));
        }
    }
    Check(!lua_pcall(L, 1, LUA_MULTRET, 0));
    if (lua_gettop(L) == padding) return false;
    Check(lua_gettop(L) == padding + 1 && lua_type(L, -1) == LUA_TUSERDATA);
    Check(lua_getmetatable(L, -1));
    lua_getfield(L, -1, "__index");
    Check(lua_rawequal(L, -1, -2));
    lua_pop(L, 1);
    lua_getfield(L, -1, "__gc");
    Check(lua_isfunction(L, -1));
    lua_pop(L, 2);
    auto** header = static_cast<gpg::RType**>(lua_touserdata(L, -1));
    Check(*header == gpg::RTYPE_Of<CLuaConOutputHandler*>());
    Check(*reinterpret_cast<CLuaConOutputHandler**>(header + 1));
    refs[id] = luaL_ref(L, LUA_REGISTRYINDEX);
    return true;
}
static void Unsubscribe(unsigned id, unsigned how) {
    lua_getglobal(L, LuaConsole::bindings[1].name);
    lua_rawgeti(L, LUA_REGISTRYINDEX, refs[id]);
    if (how == 1) {
        lua_newtable(L);
        lua_pushvalue(L, -2);
        lua_setfield(L, -2, "_c_object");
        lua_remove(L, -2);
    } else if (how == 2) {
        void* holder = lua_touserdata(L, -1);
        lua_pop(L, 1);
        lua_pushlightuserdata(L, holder);
    }
    Check(!lua_pcall(L, 1, 0, 0));
    Check(lua_gettop(L) == padding);
    luaL_unref(L, LUA_REGISTRYINDEX, refs[id]);
}
static void Emit(const char* message) {
    try { ConsolePrint("%s", message); }
    catch (const LuaRuntimeError& error) { std::printf("error(%s)", error.what()); }
    Check(lua_gettop(L) == padding);
}
static void CheckIdle() {
    lua_gc(L, LUA_GCCOLLECT, 0);
    Check(lua_gettop(L) == padding);
    lua_settop(L, 0);
}
#include "luaconsole_script.inc"

struct Payload {
    static int count;
    Payload() { ++count; }
    Payload(const Payload&) { ++count; }
    ~Payload() { --count; }
};
int Payload::count;
struct PayloadType final : gpg::RType {
    const char* GetName() const override { return "LuaTestPayload"; }
    static gpg::RRef* Copy(gpg::RRef* out, void* place, gpg::RRef* source) {
        auto* copy = ::new (place) Payload(*static_cast<Payload*>(source->mObj));
        *out = {copy, source->mType};
        return out;
    }
    static void Destroy(void* p) { static_cast<Payload*>(p)->~Payload(); }
    void Init() override {
        mSize = sizeof(Payload);
        mFuncs[4] = reinterpret_cast<void*>(Copy);
        mFuncs[5] = reinterpret_cast<void*>(Destroy);
    }
};

static void Lifetime() {
    Pad(0);
    static PayloadType type;
    gpg::RTYPE_Register(&typeid(Payload), &type);
    {
        Payload payload;
        LuaObject held;
        auto copy = held.AssignCopy(L, payload);
        Check(Payload::count == 2 && *copy.type == &type);
        held.Release();
        lua_gc(L, LUA_GCCOLLECT, 0);
        Check(Payload::count == 1);
    }
    Check(Payload::count == 0);
    // Invalid or stale removals do not dereference unowned Lua memory.
    Check(Subscribe(1, false));
    lua_rawgeti(L, LUA_REGISTRYINDEX, refs[1]);
    lua_setglobal(L, "saved");
    Unsubscribe(1, 0);
    for (unsigned i = 0; i < 3; ++i) {
        lua_getglobal(L, LuaConsole::bindings[1].name);
        if (!i) lua_getglobal(L, "saved");
        if (i == 1) lua_pushlightuserdata(L, &L);
        if (i == 2) lua_newuserdata(L, 1);
        Check(!lua_pcall(L, 1, 0, 0));
    }
    // Removal from a script callback must allow the current call to return.
    Check(!luaL_loadstring(L, "local h; seen=0; h=AddConsoleOutputReciever(function(text) "
                                "seen=seen+1; RemoveConsoleOutputReciever(h) end)"));
    Check(!lua_pcall(L, 0, 0, 0));
    ConsolePrint("self removal");
    ConsolePrint("already removed");
    lua_getglobal(L, "seen");
    Check(lua_tointeger(L, -1) == 1);
    lua_pop(L, 1);

    // A dropped return value keeps its receiver registered until VM close.
    Check(Subscribe(2, false));
    luaL_unref(L, LUA_REGISTRYINDEX, refs[2]);
    lua_gc(L, LUA_GCCOLLECT, 0);
    closing = true;
    ConsolePrint("retained");
    Check(retained == 1);
    lua_close(L);
    L = nullptr;
    ConsolePrint("after close");
    Check(retained == 1);
}
int main(int argc, char** argv) {
    int result = Run(argc > 1 ? std::atoi(argv[1]) : 256);
    Lifetime();
    return result;
}
