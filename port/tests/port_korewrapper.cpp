#include "../src/moho/KoreReflection.h"
#include "../src/moho/LuaObject.h"
#include "../src/moho/ScriptState.h"
#include <cstdlib>
extern "C" {
#include <lua.h>
}

namespace korewrapper {
using namespace Moho;
using namespace gpg;
struct VM {
    ScriptState state;
    lua_State* L=state.Get();
    void Run(const std::string& code) {
        if (!state.Run(code,"@fixture") && !lua_gettop(L)) return;
        std::fprintf(stderr,"Lua wrapper: %s\n",lua_tostring(L,-1));
        std::abort();
    }
    void Save(FILE* f,bool first) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(f,[](FILE*){}));
        Kore::LuaArchive session(a,L);
        lua_getglobal(L,"t");
        LuaObject obj(L,-1);
        auto* co=lua_tothread(L,-1);
        lua_pop(L,1);
        auto save=[&]() { a.Write(RTYPE_Of<LuaObject>(),&obj,nullptr); };
        if (first) save();
        a.WritePointer(Kore::LuaStateRef(co),kTrackOwned,nullptr);
        if (!first) save();
        a.WritePointer(Kore::LuaStateRef(co),kTrackUnowned,nullptr);
        if (!co || lua_gettop(L) || a.mResets) std::abort();
    }
    void Load(FILE* f,bool first,bool owned) {
        BinaryReadArchive a(std::shared_ptr<FILE>(f,[](FILE*){}));
        Kore::LuaArchive session(a,L);
        LuaObject obj;
        auto load=[&]() { a.Read(RTYPE_Of<LuaObject>(),&obj,nullptr); };
        if (first) load();
        auto* co=Kore::ReadLuaState(a,nullptr,owned);
        if (!first) load();
        if (!co || Kore::ReadLuaState(a,nullptr)!=co) std::abort();
        lua_gc(L,LUA_GCCOLLECT,0);
        if (!obj.Push() || lua_tothread(L,-1)!=co) std::abort();
        lua_setglobal(L,"t");
        if (lua_gettop(L)) std::abort();
    }
};
} // namespace korewrapper
#include "korewrapper_script.inc"

int main(int argc,char** argv) {
    Moho::Kore::RegisterReflection();
    return korewrapper::Run(argc,argv,"korewrapper64.tmp");
}
