#include "../src/moho/ScriptAccess.h"
#include "../src/moho/ScriptState.h"
#include "gpg/LuaChunk.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
extern "C" {
#include <lua.h>
}

namespace access_test {
using namespace Moho;
static void Metadata(unsigned n) {
    struct Type final : gpg::RType {
        const char* GetName() const override { return "ScriptFixture"; }
    } type;
    type.mFields.resize(n);
    gpg::RRef ref{nullptr,&type};
    std::printf("%s %s %u ",ScriptTypeName({}),ScriptTypeName(ref),ScriptFieldCount(ref));
}
static void Evaluate(const char* input,int index) {
    ScriptState state;
    auto* L=state.Get();
    char source[128];
    std::snprintf(source,sizeof(source),"sample=%s env={v='local'} v='outer'",input);
    if (state.Run(source,"@fixture")) std::abort();
    lua_getglobal(L,"sample");
    std::printf("%d",LuaStringCompatible(LuaObject(L,-1)));
    for (int i=-3;i<=3;++i) std::printf("%d",LuaStringCompatible(L,i));
    lua_pop(L,1);
    if (gpg::LoadLuaChunk(L,"return v","@fixture")) std::abort();
    lua_getglobal(L,"env");
    LuaSetEnvironment(L,index);
    if (lua_gettop(L)!=1 || lua_pcall(L,0,1,0)) std::abort();
    std::printf(" %s\n",lua_tostring(L,-1));
    lua_pop(L,1);
}
static int TryUserdata(lua_State* L) {
    lua_newuserdata(L,4);
    lua_newtable(L);
    LuaSetEnvironment(L,1);
    return 0;
}
static void RestrictedEnvironment() {
    ScriptState state;
    auto* L=state.Get();
    lua_pushcfunction(L,TryUserdata);
    if (!lua_pcall(L,0,0,0) || std::strcmp(lua_tostring(L,-1),
        "Setting of userdata environments is disabled.")) std::abort();
}
} // namespace access_test
#include "scriptaccess_script.inc"
int main(int argc,char** argv) {
    access_test::RestrictedEnvironment();
    return access_test::Run(argc>1 ? std::atoi(argv[1]) : 256);
}
