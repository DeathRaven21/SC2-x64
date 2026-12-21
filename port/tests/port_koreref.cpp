#include "../src/moho/KoreReflection.h"
#include "../src/moho/LuaFactory.h"
#include "../src/moho/BlueprintType.h"
#include "../src/moho/LuaObject.h"
#include "../src/moho/ScriptState.h"
#include <cstdlib>
extern "C" {
#include <lua.h>
}
namespace koreref {
using namespace Moho;
struct VM {
    ScriptState state;
    lua_State* L=state.Get();
    void Run(const std::string& code) {
        if (!state.Run(code,"@fixture") && !lua_gettop(L)) return;
        std::fprintf(stderr,"Lua object: %s\n",lua_tostring(L,-1));
        std::abort();
    }
    void Save(FILE* f) {
        gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(f,[](FILE*){}));
        Kore::LuaArchive binding(a,L);
        LuaObject empty;
        a.Write(gpg::RTYPE_Of<LuaObject>(),&empty,nullptr);
        for (auto* name:{"a","b","c","d","e","f"}) {
            lua_getglobal(L,name);
            LuaObject obj(L,-1);
            lua_pop(L,1);
            a.Write(gpg::RTYPE_Of<LuaObject>(),&obj,nullptr);
        }
        if (lua_gettop(L) || a.mResets) std::abort();
    }
    void Load(FILE* f) {
        gpg::BinaryReadArchive a(std::shared_ptr<FILE>(f,[](FILE*){}));
        Kore::LuaArchive binding(a,L);
        LuaObject obj;
        a.Read(gpg::RTYPE_Of<LuaObject>(),&obj,nullptr);
        if (obj.State()) std::abort();
        for (auto* name:{"a","b","c","d","e","f"}) {
            a.Read(gpg::RTYPE_Of<LuaObject>(),&obj,nullptr);
            if (obj.State()!=L || !obj.Push()) std::abort();
            lua_setglobal(L,name);
        }
        if (lua_gettop(L)) std::abort();
    }
};
// A table's first value may itself deserialize a reference to that table.
// The later entries must reach the original Lua identity after the read.
struct Payload { LuaObject table; };
static void NestedTable() {
    static BlueprintType<Payload> type("TablePayload",".?AUTablePayload@koreref@@",[](auto& t){ t.Defaults(); });
    static gpg::SerSaveLoadHelper<Payload> fields(
        [](gpg::ReadArchive* a,void* p,int,gpg::RRef*) {
            a->Read(gpg::RTYPE_Of<LuaObject>(),&static_cast<Payload*>(p)->table,nullptr);
        },
        [](gpg::WriteArchive* a,void* p,int,gpg::RRef*) {
            a->Write(gpg::RTYPE_Of<LuaObject>(),&static_cast<Payload*>(p)->table,nullptr);
        });
    gpg::SER_RunHelpers();
    VM vm;
    auto* L=vm.L;
    auto file=std::shared_ptr<FILE>(std::tmpfile(),&std::fclose);
    if (!file) std::abort();
    lua_createtable(L,2,0);
    auto* source=static_cast<Payload*>(LuaPushDefault(L,gpg::RTYPE_Of<Payload>()).object);
    lua_rawseti(L,-2,1);
    lua_pushnumber(L,83);
    lua_rawseti(L,-2,2);
    source->table=LuaObject(L,-1);
    {
        gpg::BinaryWriteArchive a(file);
        Kore::LuaArchive graph(a,L);
        a.Write(gpg::RTYPE_Of<LuaObject>(),&source->table,nullptr);
    }
    source->~Payload();
    std::rewind(file.get());
    LuaObject restored;
    {
        gpg::BinaryReadArchive a(file);
        Kore::LuaArchive graph(a,L);
        a.Read(gpg::RTYPE_Of<LuaObject>(),&restored,nullptr);
    }
    if (!restored.Push() || lua_rawequal(L,-1,-2) || lua_objlen(L,-1)!=2) std::abort();
    lua_rawgeti(L,-1,1);
    auto** header=static_cast<gpg::RType**>(lua_touserdata(L,-1));
    if (!header || *header!=&type) std::abort();
    auto* child=reinterpret_cast<Payload*>(header+1);
    if (!child->table.Push() || !lua_rawequal(L,-1,-3)) std::abort();
    lua_rawgeti(L,-1,2);
    if (lua_tonumber(L,-1)!=83) std::abort();
    child->~Payload();
    lua_settop(L,0);
}
} // namespace koreref
#include "koreref_script.inc"
int main(int argc,char** argv) {
    Moho::Kore::RegisterReflection();
    koreref::NestedTable();
    return koreref::Run(argc,argv,"koreref64.tmp");
}
