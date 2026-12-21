#include "../src/moho/StrategicIconState.h"
#include "../src/moho/BatchCache.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/LuaObject.h"
#include "iconpalette_fixture.h"
extern "C" {
#include <lua.h>
}

int main(int argc,char** argv) {
    using namespace iconpalette;
    using namespace Moho;
    ScriptState vm;
    LuaObject environment(vm.Get(),LUA_GLOBALSINDEX);
    BatchTextureCache textures;
    return Run(argc,argv,[&](const std::string& script) {
        if (vm.Run(script,"@palette")) std::abort();
        draw::StrategicIconState state(textures,environment);
        Print(dynamic_cast<CD3DSolidBatchTexture&>(*state.icons.white).Color());
        for (auto& layer:state.layers) {
            if (!layer.empty()) std::abort();
            Print(U(layer.capacity()));
        }
        Print(state.colors.self);
        for (auto color:state.colors.alliance) Print(color);
        Print(state.colors.unidentified);
        if (lua_gettop(vm.Get())) std::abort();
    });
}
