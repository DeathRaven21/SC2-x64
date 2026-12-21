#include "LuaConsole.h"
#include <memory>
extern "C" {
#include <lua.h>
}

namespace Moho {

gpg::RType* CLuaConOutputHandler::GetClass() const {
    return gpg::RTYPE_Of<CLuaConOutputHandler>();
}
gpg::RRef CLuaConOutputHandler::GetDerivedObjectRef() { return {this, GetClass()}; }

namespace {
using Receiver = CLuaConOutputHandler;
using Pointer = gpg::RPointerType<Receiver>;

class CLuaConOutputHandlerTypeInfo final : public gpg::RType {
public:
    CLuaConOutputHandlerTypeInfo() { gpg::RTYPE_Register(&typeid(Receiver), this, ".?AVCLuaConOutputHandler@Moho@@"); }
    const char* GetName() const override { return "CLuaConOutputHandler"; } // 0x422990
    void Init() override { // 0x422970
        mSize = sizeof(Receiver);
        // RObject is the second base at +0x0c on x86 (0x4248a0).
        Receiver sample{LuaObject{}};
        auto* base = static_cast<gpg::RObject*>(&sample);
        auto offset = reinterpret_cast<char*>(base) - reinterpret_cast<char*>(&sample);
        auto* type = gpg::RTYPE_Of<gpg::RObject>();
        AddBase({type->GetName(), type, int(offset)});
        Finish();
    }
};

// Keep the Lua handle live until removal or VM shutdown. Otherwise collecting
// a discarded return value could leave a handler linked to a closed VM.
void Unregister(lua_State* state, int index) {
    // 0x4249f0 accepts a table containing _c_object or the userdata itself.
    const int top = lua_gettop(state);
    if (lua_istable(state, index)) {
        lua_getfield(state, index, "_c_object");
        index = -1;
    }
    void* data = LuaUserdata(state, index);
    if (data) {
        // Accept light pointers only when they address a live holder issued
        // by this VM. A foreign userdata is never interpreted as an RRef.
        lua_pushlightuserdata(state, data);
        lua_rawget(state, LUA_REGISTRYINDEX);
        if (lua_type(state, -1) == LUA_TUSERDATA && lua_touserdata(state, -1) == data &&
            lua_objlen(state, -1) == sizeof(gpg::RType*) + sizeof(Receiver*)) {
            auto** header = static_cast<gpg::RType**>(data);
            if (*header == Pointer::Get()) {
                Receiver** slot = Pointer::FromRef({header + 1, *header});
                if (slot && *slot) {
                    Receiver* handler = *slot;
                    *slot = nullptr;
                    lua_pushlightuserdata(state, data);
                    lua_pushnil(state);
                    lua_rawset(state, LUA_REGISTRYINDEX);
                    RemoveConsoleOutputHandler(*handler);
                    delete handler;
                }
            }
        }
    }
    lua_settop(state, top);
}
int Collect(lua_State* state) {
    Unregister(state, 1);
    return LuaObject::FinalizeCopy(state);
}

int Add(lua_State* state) { // 0x422a50, 0x422ac0
    if (!LuaIsFunction(state, 1)) return 0;
    auto owner = std::make_unique<Receiver>(LuaObject(state, 1));
    Receiver* handler = owner.get();
    Pointer::Get();
    LuaObject result;
    auto storage = result.AssignCopy(state, handler, Collect); // 0x424900
    AddConsoleOutputHandler(*handler);
    result.Push();
    if (result.State() != state) lua_xmove(result.State(), state, 1);
    lua_pushlightuserdata(state, storage.type);
    lua_pushvalue(state, -2);
    lua_rawset(state, LUA_REGISTRYINDEX);
    owner.release();
    return 1;
}
int Remove(lua_State* state) { // 0x422c50, 0x422cc0
    Unregister(state, 1);
    return 0;
}
} // namespace

// Preserve the original exported spelling of both names.
const LuaBinding LuaConsole::bindings[2] = {
    {"AddConsoleOutputReciever", "handler AddConsoleOutputReciever(func(text))", Add}, // 0x422a60
    {"RemoveConsoleOutputReciever", "RemoveConsoleOutputReciever(handler)", Remove}    // 0x422c60
};
void LuaConsole::RegisterReflection() {
    static CLuaConOutputHandlerTypeInfo info;
}
void LuaConsole::Register(lua_State* state) {
    RegisterReflection();
    RegisterLuaBindings(state, bindings, 2, nullptr);
}

} // namespace Moho
