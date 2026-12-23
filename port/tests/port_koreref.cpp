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

// One closure owns a cell whose table contains a reflected object. Reading
// that object's second closure materializes the same cell before ReadValue
// has returned. Both closures must still see and update one live identity.
static void NestedCell() {
    VM vm;
    auto* L=vm.L;
    auto file=std::shared_ptr<FILE>(std::tmpfile(),&std::fclose);
    if (!file) std::abort();
    auto* source=static_cast<Payload*>(LuaPushDefault(L,gpg::RTYPE_Of<Payload>()).object);
    lua_setglobal(L,"holder");
    vm.Run(R"lua(
        __serialize_name_for_object={[_G]='g'}
        __serialize_object_for_name={g=_G}
        local cell={holder,83}
        function outer() return cell end
        function inner(next)
            local previous=cell
            cell=next
            return previous
        end
    )lua");
    lua_getglobal(L,"inner");
    source->table=LuaObject(L,-1);
    lua_pop(L,1);
    lua_getglobal(L,"outer");
    {
        LuaObject root(L,-1);
        gpg::BinaryWriteArchive a(file);
        Kore::LuaArchive graph(a,L);
        a.Write(gpg::RTYPE_Of<LuaObject>(),&root,nullptr);
    }
    lua_pop(L,1);
    source->~Payload();
    std::rewind(file.get());
    LuaObject restored;
    {
        gpg::BinaryReadArchive a(file);
        Kore::LuaArchive graph(a,L);
        a.Read(gpg::RTYPE_Of<LuaObject>(),&restored,nullptr);
    }
    if (!restored.Push()) std::abort();
    lua_setglobal(L,"readback");
    vm.Run("collectgarbage('collect'); before=readback(); assert(before[2]==83 and before~=outer())");
    lua_getglobal(L,"before");
    lua_rawgeti(L,-1,1);
    auto** header=static_cast<gpg::RType**>(lua_touserdata(L,-1));
    if (!header || *header!=gpg::RTYPE_Of<Payload>()) std::abort();
    auto* child=reinterpret_cast<Payload*>(header+1);
    if (!child->table.Push()) std::abort();
    lua_setglobal(L,"replace");
    lua_pop(L,2);
    vm.Run("local next={}; assert(replace(next)==before and readback()==next and outer()[2]==83)");
    child->~Payload();
}

// The reflected holder points back to the very function being read. In
// the first case the holder is in the environment, in the second it is
// an upvalue. Neither the parent nor the child may receive a replacement
// closure once the remaining archive fields arrive.
static void NestedFunction(bool environment) {
    VM vm;
    auto* L=vm.L;
    auto file=std::shared_ptr<FILE>(std::tmpfile(),&std::fclose);
    if (!file) std::abort();
    auto* source=static_cast<Payload*>(LuaPushDefault(L,gpg::RTYPE_Of<Payload>()).object);
    lua_setglobal(L,"holder");
    vm.Run(R"lua(
        __serialize_name_for_object={[_G]='g'}
        __serialize_object_for_name={g=_G}
    )lua");
    vm.Run(environment?R"lua(
        local n=83
        function outer(add) n=n+add return holder,n end
        setfenv(outer,{holder=holder})
    )lua":R"lua(
        local n,object=83,holder
        function outer(add) n=n+add return object,n end
    )lua");
    lua_getglobal(L,"outer");
    source->table=LuaObject(L,-1);
    lua_pop(L,1);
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
    if (!restored.Push()) std::abort();
    lua_setglobal(L,"readback");
    vm.Run("collectgarbage('collect'); local n; result,n=readback(6); assert(n==89 and result~=holder)");
    lua_getglobal(L,"result");
    auto** header=static_cast<gpg::RType**>(lua_touserdata(L,-1));
    if (!header || *header!=gpg::RTYPE_Of<Payload>()) std::abort();
    auto* child=reinterpret_cast<Payload*>(header+1);
    if (!child->table.Push()) std::abort();
    lua_setglobal(L,"nested");
    lua_pop(L,1);
    vm.Run("assert(nested==readback); local object,n=nested(4); assert(n==93 and object==result)");
    child->~Payload();
}

// A suspended Lua frame contains a reflected payload which points back
// to the coroutine. Keep the coroutine identity while its stack, globals,
// open captured variable and continuation are still arriving.
static void NestedThread() {
    VM vm;
    auto* L=vm.L;
    auto file=std::shared_ptr<FILE>(std::tmpfile(),&std::fclose);
    if (!file) std::abort();
    auto* source=static_cast<Payload*>(LuaPushDefault(L,gpg::RTYPE_Of<Payload>()).object);
    lua_setglobal(L,"holder");
    vm.Run(R"lua(
        __serialize_name_for_object={[_G]='g',[coroutine.yield]='yield'}
        __serialize_object_for_name={g=_G,yield=coroutine.yield}
        thread=coroutine.create(function(child)
            local n=83
            local function update(add) n=n+add end
            local add=coroutine.yield(n)
            update(add)
            return child,n
        end)
        local ok,n=coroutine.resume(thread,holder)
        assert(ok and n==83)
    )lua");
    lua_getglobal(L,"thread");
    source->table=LuaObject(L,-1);
    lua_pop(L,1);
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
    if (!restored.Push()) std::abort();
    lua_setglobal(L,"readback");
    vm.Run(R"lua(
        collectgarbage('collect')
        assert(readback~=thread and coroutine.status(readback)=='suspended')
        local ok,n
        ok,result,n=coroutine.resume(readback,9)
        assert(ok and result~=holder and n==92 and coroutine.status(readback)=='dead')
    )lua");
    lua_getglobal(L,"result");
    auto** header=static_cast<gpg::RType**>(lua_touserdata(L,-1));
    if (!header || *header!=gpg::RTYPE_Of<Payload>()) std::abort();
    auto* child=reinterpret_cast<Payload*>(header+1);
    if (!child->table.Push() || !restored.Push() || !lua_rawequal(L,-1,-2)) std::abort();
    lua_pop(L,3);
    child->~Payload();
}
} // namespace koreref
#include "koreref_script.inc"
int main(int argc,char** argv) {
    Moho::Kore::RegisterReflection();
    koreref::NestedTable();
    koreref::NestedCell();
    koreref::NestedFunction(true);
    koreref::NestedFunction(false);
    koreref::NestedThread();
    return koreref::Run(argc,argv,"koreref64.tmp");
}
