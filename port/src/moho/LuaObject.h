#pragma once
#include "LuaBindings.h"
#include "gpg/RType.h"
#include <optional>

namespace Moho {

class LuaRuntimeError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// The game's LuaPlus object holds a value on the root state's reference
// list. A native registry reference keeps it alive even after its source
// coroutine disappears. Release all values before closing the Lua VM.
class LuaObject {
public:
    LuaObject() = default;
    LuaObject(lua_State*, int index);           // 0x4269b0
    LuaObject(const LuaObject&);                // 0x4239a0, 0x4268a0
    LuaObject& operator=(const LuaObject&);     // 0x426620
    void Release() { mRef.reset(); }           // 0x422870
    lua_State* State() const { return mRef ? mRef->State() : nullptr; }

    bool Push() const;                          // 0x4267e0
    LuaArgument PushArgument() const;           // 0x426800
    LuaArgument PushArgument(lua_State* target) const; // 0x500bf0
    int Type() const;                          // 0x50d8a0
    bool IsUserdata() const;                    // 0x426560
    void Call(const char* text) const;          // 0x424800

    // Both pointers refer to the new userdata and are borrowed. Its type
    // header precedes the copy of the reflected value.
    struct Storage { void* object; gpg::RType** type; };
    // The native type must fit directly behind a pointer-sized header.
    // A custom collector receives the same type upvalue as FinalizeCopy.
    using Collector = int (*)(lua_State*);
    template<class T> Storage AssignCopy(lua_State* state, T& value, Collector gc = FinalizeCopy) {
        static_assert(alignof(T) <= alignof(void*));
        return AssignRefCopy(state, gpg::REF_Make(&value), gc);
    }
    static int FinalizeCopy(lua_State*);

    Storage AssignRefCopy(lua_State*, gpg::RRef, Collector = FinalizeCopy); // 0x4266c0

private:
    void Assign(lua_State*, int index);
    std::optional<LuaReference> mRef;
};

bool LuaIsUserdata(lua_State*, int index);      // 0x426540
void* LuaUserdata(lua_State*, int index);       // 0x4265e0
bool LuaIsFunction(lua_State*, int index);      // 0x426a10, 0x426a50
void LuaPop(lua_State*, int count);             // 0x426690

} // namespace Moho
