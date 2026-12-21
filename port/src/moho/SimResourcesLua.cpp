#include "SimResources.h"
#include "LuaBindings.h"
#include "SimBoot.h"
#include "gpg/Log.h"
#include <cstring>

namespace Moho {
namespace {
int CreateResourceDeposit(lua_State* state) {                                  // 0x5e9820, 0x5e9890
    // SetupSession allocates the deposit list after simInit has already
    // installed this callback. Resolve it on each call in a live simulation.
    auto* resources=static_cast<ISimResources*>(LuaBindingContext(state));
    if (!resources) {
        if (auto* sim=SIM_FromLua(state)) resources=sim->mResources;
    }
    LuaStack args(state);
    const char* name=args[1].ToString();
    gpg::Vector3 pos{args[2].ToNumber(),args[3].ToNumber(),args[4].ToNumber()};
    int size=args[5].ToInteger();
    EResourceType type=RESTYPE_None;
    if (name && std::strcmp(name,"Mass")==0) type=RESTYPE_Mass;
    else if (name && std::strcmp(name,"Hydrocarbon")==0) type=RESTYPE_Hydrocarbon;
    else gpg::LOG_Printf("unknown resource deposit type: %s",name ? name : "");
    if (resources && args.Top()) resources->Add(type,pos,{size,size});
    // No value is pushed. Lua returns the last supplied argument.
    return args.Top() ? 1 : 0;
}
} // namespace

const LuaBinding& ISimResources::Binding() {
    static const LuaBinding binding{"CreateResourceDeposit","type, x, y, z, size",CreateResourceDeposit};
    return binding;
}
} // namespace Moho
