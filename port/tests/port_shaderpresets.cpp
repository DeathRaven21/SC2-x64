#include "shaderpresets_fixture.h"
#include "../src/moho/ShaderPresets.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace presets {
using namespace Moho;
static void Print(const ShaderPresets::Map& map,bool sampler) {
    for (const auto& [key,list]:map) {
        std::printf(" [%s]",key.c_str());
        for (auto field:list) {
            if (!sampler && field.extra) std::abort();
            State(field.state,field.value,field.extra);
        }
    }
    std::printf("|");
}

void Test(const char* force) {
    ShaderPresets library;
    if (!library.Load(&device,path,chunk)) std::abort();
    Print(library.samplers,true);
    Print(library.renderStates,false);
    library.ForcePointFilter(force);
    Print(library.samplers,true);
}

void TestInsert(U i) {
    ShaderStates data{{1,2,3},{4,5,6},{7,8,9}};
    data.reserve(5);
    auto at=data.insert(data.begin()+i%4,ShaderState{i,i+1,i+2});
    if (at!=data.begin()+i%4 || data.size()!=4) std::abort();
    for (auto& entry:data) State(entry.state,entry.value,entry.extra);
}

static void CheckInputs() {
    ScriptState state;
    ShaderPresets library;
    auto* L=state.Get();
    if (library.Load(&device,"@empty","") || library.Load(&device,"@syntax","Presets=}") ||
        library.Load(&device,"@bad","missing()")) std::abort();
    if (state.Run("Presets={SamplerStates={A={MinFilter='point'}},RenderStates={}}","@preset"))
        std::abort();
    lua_pushnumber(L,14);
    if (!library.Read(&device,L,LUA_GLOBALSINDEX) || lua_gettop(L)!=1 ||
        lua_tonumber(L,1)!=14 || library.samplers.at("a").at(0).value!=1) std::abort();
    if (!library.Load(&device,"@duplicate","Presets={SamplerStates={a={MinFilter='linear'}},RenderStates={}}") ||
        library.samplers.size()!=1 || library.samplers.at("A").at(0).value!=1) std::abort();
}
} // namespace presets

int main(int argc,char** argv) {
    int result=presets::Run(argc,argv);
    presets::CheckInputs();
    return result;
}
