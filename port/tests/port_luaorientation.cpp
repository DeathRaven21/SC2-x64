#include "lua_vector_vm.h"
#include "../src/moho/LuaOrientation.h"
#include "luaorientation_fixture.h"

namespace luavectors {
struct NativeOrientation : Native {
    NativeOrientation() : Native(LuaOrientationBindings,4) {
        RegisterLuaOrientation(L);
        Check(!lua_gettop(L));
        // Numeric objects can be interpreted as addresses by the original.
        // The native bindings return a protected Lua error instead.
        Run("assert(not pcall(OrientFromDir,2)) "
            "assert(not pcall(MinLerp,.3,{},42)) "
            "assert(not pcall(MinSlerp,.3,42,{}))");
    }
};
} // namespace luavectors
int main(int argc,char** argv) {
    return luavectors::TestOrientation<luavectors::NativeOrientation>(argc>1 ? std::atoi(argv[1]) : 1024);
}
