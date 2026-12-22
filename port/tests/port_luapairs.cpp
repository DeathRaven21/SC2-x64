#include "../src/moho/KoreReflection.h"
#include "../src/moho/SimLuaArchive.h"
#include "../src/moho/LuaTable.h"
#include "../src/moho/ScriptState.h"
#include <cstdlib>
extern "C" {
#include <lua.h>
}

namespace luapairs {
using namespace Moho;
struct VM {
    ScriptState state;
    lua_State* L=state.Get();
    void Run(const std::string& code) {
        if (!state.Run(code,"@pairs") && !lua_gettop(L)) return;
        std::fprintf(stderr,"script pair failure: %s\n",lua_tostring(L,-1));
        std::abort();
    }
    unsigned Count() {
        unsigned count=LuaTableCount(LuaRawField(SimGlobals(L),"world"));
        if (lua_gettop(L)) std::abort();
        return count;
    }
    void Save(FILE* file) {
        gpg::BinaryWriteArchive archive(std::shared_ptr<FILE>(file,[](FILE*){}));
        Kore::LuaArchive session(archive,L);
        WriteScriptPairs(archive,LuaRawField(SimGlobals(L),"world"));
        if (lua_gettop(L) || archive.mResets) std::abort();
    }
    void Load(FILE* file) {
        gpg::BinaryReadArchive archive(std::shared_ptr<FILE>(file,[](FILE*){}));
        Kore::LuaArchive session(archive,L);
        ReadScriptPairs(archive,LuaRawField(SimGlobals(L),"world"));
        if (lua_gettop(L)) std::abort();
    }
};
} // namespace luapairs
#include "luapairs_fixture.h"

int main(int argc,char** argv) {
    Moho::Kore::RegisterReflection();
    return luapairs::Run(argc,argv,"luapairs64.tmp");
}
