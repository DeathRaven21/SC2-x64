#pragma once
#include "LuaObject.h"

namespace Moho {

// A factory has one numeric index shared by all states. Each state caches
// the result of Create independently, in __factory_objects[index].
class LuaFactory {
public:
    LuaFactory();
    LuaFactory(const LuaFactory&) = delete;
    LuaFactory& operator=(const LuaFactory&) = delete;
    virtual ~LuaFactory() = default;
    LuaObject Get(lua_State*) const;                                          // 0x500cb0
    int Index() const { return mIndex; }
private:
    virtual LuaObject Create(lua_State*) const = 0;
    int mIndex;
};

// The first call on a state leaves the registry lookup's nil on the stack.
// Subsequent calls leave the stack unchanged. LuaFactory::Get preserves this.
LuaObject LuaRefMetatable(lua_State*);                                        // 0x5090f0
class LuaMetatableFactory final : public LuaFactory {
    LuaObject Create(lua_State* state) const override {                       // 0x4d23f0
        return LuaRefMetatable(state);
    }
};

// Only types already exposed to this VM may be constructed by script
// text archives. Binary saves use the engine reflection registry.
void LuaRegisterUserDataType(lua_State*,gpg::RType*);
bool LuaHasUserDataType(lua_State*,gpg::RType*);

// Push one userdata containing [RType*, object]. The caller installs the
// metatable. A missing placement constructor throws LuaRuntimeError.
LuaObject::Storage LuaPushDefault(lua_State*,gpg::RType*);                     // 0x509240

// Push one userdata copied by the reflected placement-copy slot.
// If that slot throws there is no residual userdata on the Lua stack.
LuaObject::Storage LuaPushCopy(lua_State*,gpg::RRef source);                  // 0x5092d0

} // namespace Moho
