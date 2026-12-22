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
    int result=Run(argc,argv,[&](const std::string& script) {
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

    // The scene owns its palette. Temporary and replaced palettes must
    // release their white texture even if no icons have been loaded.
    using State=draw::StrategicIconState;
    auto make=[&] { return std::make_unique<State>(textures,environment); };
    std::unique_ptr<State> owner;
    auto temp=make();
    auto white=temp->icons.white;
    temp.reset();
    if (white.use_count()!=1) std::abort();
    owner=make();
    temp=make();
    auto* old=owner.get();
    auto* next=temp.get();
    temp.swap(owner);
    if (temp.get()!=old || owner.get()!=next || white.use_count()!=3) std::abort();
    temp.reset();
    owner=make();
    owner.reset();
    if (white.use_count()!=1 || lua_gettop(vm.Get())) std::abort();
    return result;
}
