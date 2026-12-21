#include "../src/moho/LuaTransfer.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SoundLua.h"
#include "../src/moho/AudioEvent.h"
#include "gpg/MemBufferStream.h"
#include "luatransfer_fixture.h"
extern "C" {
#include <lua.h>
}
namespace transfer {
using namespace Moho;
static void Show(const LuaObject& o,const void* value) {
    auto arg=o.PushArgument();
    int tag=arg.Type();
    Check(o.Type()==(tag==LUA_TNONE ? LUA_TNIL : tag));
    std::printf("%d ",tag);
    auto* L=o.State();
    if (tag==LUA_TSTRING) std::printf("%u ",unsigned(lua_objlen(L,-1)));
    if (tag>=LUA_TTABLE) std::printf("%d ",lua_topointer(L,-1)==value);
    if (tag==LUA_TUSERDATA) {
        auto** header=static_cast<gpg::RType**>(lua_touserdata(L,-1));
        Check(*header==gpg::RTYPE_Of<SoundHandle>());
        Bytes(reinterpret_cast<const SoundHandle*>(header+1)->name);
    }
    if (L) lua_pop(L,1);
    Bytes(LuaEncode(o));
}
struct External : gpg::Stream {
    Queue q;
    unsigned VirtRead(char* dst,unsigned n) override { return q.Read(dst,n); }
    void VirtUnGetByte(int byte) override { q.Undo(byte); }
    bool VirtWrite(const char* src,unsigned n) override { return q.Write(src,n); }
};
struct VM {
    ScriptState source,dest;
    lua_State* L=source.Get();
    void Run(const std::string& code) {
        Check(!source.Run(code,"@fixture") && !lua_gettop(L));
    }
    void Test(unsigned i) {
        LuaObject value;
        if (i%24==23) {
            SoundHandle handle;
            handle.name="fixture-event-with-a-long-name-"+std::to_string(i);
            value.AssignCopy(L,handle);
            value.Push();
        } else {
            lua_getglobal(L,"v");
            value=LuaObject(L,-1);
        }
        auto* id=lua_topointer(L,-1);
        lua_pop(L,1);
        gpg::MemBufferStream stream(1+i%11);
        auto complete=LuaWriteObject(value,stream);
        std::printf("%u ",unsigned(complete));
        auto encoded=LuaEncode(value);
        Check(std::string(stream.mWriteStart,stream.mWritePos)==encoded);
        Bytes(encoded);
        std::printf("%u ",unsigned(LuaPeekByte(stream)));
        auto fromStream=LuaReadObject(stream,dest.Get());
        std::printf("%u %u ",unsigned(stream.mReadPos-stream.mReadStart),unsigned(LuaPeekByte(stream)));
        auto fromText=LuaDecode(encoded,dest.Get());
        auto same=LuaCopyObject(value,L);
        auto cross=LuaCopyObject(value,dest.Get());
        for (auto* item:{&fromStream,&fromText,&same,&cross}) Show(*item,id);
        External e;
        Check(LuaWriteObject(value,e)==complete && e.q.data==encoded);
        auto external=LuaReadObject(e,dest.Get());
        Check(LuaEncode(external)==LuaEncode(fromStream));
        e.q.Print();
        LuaStack stack(L);
        for (auto name:{"1","2","3","4","5","6"}) lua_pushstring(L,name);
        Check(!stack.Insert(0) && !stack.Insert(7) && !stack.Insert(-7));
        Check(stack.Insert(Index(i)));
        for (int n=1;n<=6;++n) std::putchar(lua_tostring(L,n)[0]);
        lua_pop(L,6);
        Check(!lua_gettop(L) && !lua_gettop(dest.Get()));
    }
};
static void Invalid() {
    VM vm;
    vm.Run("v={} v[1]=v");
    lua_getglobal(vm.L,"v");
    LuaObject cycle(vm.L,-1);
    lua_pop(vm.L,1);
    try { LuaEncode(cycle); std::abort(); } catch (const LuaRuntimeError&) {}
    try { LuaCopyObject(cycle,vm.L); std::abort(); } catch (const LuaRuntimeError&) {}
    try { LuaCopyObject(cycle,vm.dest.Get()); std::abort(); } catch (const LuaRuntimeError&) {}
    try { LuaDecode(std::string(136,4),vm.L); std::abort(); } catch (const LuaRuntimeError&) {}
    Check(!lua_gettop(vm.L) && !lua_gettop(vm.dest.Get()));
    for (auto data:{std::string(),std::string(4,0),std::string(1,3),std::string(1,7)}) {
        auto result=LuaDecode(data,vm.L);
        Check(result.Push() && lua_isnil(vm.L,-1));
        lua_pop(vm.L,1);
    }
}
} // namespace transfer

int main(int argc,char** argv) {
    Moho::RegisterSoundHandleType();
    transfer::Invalid();
    return transfer::Run<transfer::VM>(argc,argv);
}
