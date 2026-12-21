#include "../src/moho/ScriptObject.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/KoreReflection.h"
#include "scriptobjser_fixture.h"
extern "C" {
#include <lua.h>
}

namespace scriptobjser {
using namespace Moho;
using namespace gpg;

struct Object final : CScriptObject {
    RType* GetClass() const override { return RTYPE_Of<CScriptObject>(); }
    RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
};
struct Native {
    ScriptState state;
    lua_State* L=state.Get();
    Object empty,live;
    Native() { CScriptObject::Register(L); }
    void Run(const std::string& code) {
        if (!state.Run(code,"@fixture") && !lua_gettop(L)) return;
        std::fprintf(stderr,"scriptobjser: %s\n",lua_tostring(L,-1));
        std::abort();
    }
    void Attach() {
        lua_getglobal(L,"current");
        Check(live.Attach(LuaObject(L,-1)));
        lua_settop(L,0);
    }
    void Pointer(bool present) {
        using Ptr=RPointerType<CScriptObject>;
        auto* type=live.GetClass();
        auto* ptr=Ptr::Get();
        auto* iface=ptr->IsIndexed();
        Check(iface && iface==ptr->IsPointer());
        CScriptObject* target=present ? &live : nullptr;
        auto ref=Ptr::MakeRef(&target);
        auto obj=Ptr::ObjectRef(target);
        Check(ref.mType==ptr && ref.mObj==&target && obj.mType==type && obj.mObj==target);
        auto elem=iface->SubscriptIndex(&target,0);
        Check(elem.mObj==target && elem.mType==type && iface->GetCount(&target)==int(present));
        CheckText(ptr->GetLexical(ref),reinterpret_cast<std::uintptr_t>(target));
        TrackedPointerInfo tracked{target,type,{},kTrackUnowned};
        CScriptObject* copy=&empty;
        iface->AssignPointer(&copy,&tracked);
        Check(copy==target);
        auto created=ptr->NewRef();
        Check(created.mType==ptr && created.mObj);
        created.Delete();
        RRef out{};
        reinterpret_cast<RRef* (*)(RRef*,RRef*)>(ptr->mFuncs[1])(&out,&ref);
        Check(out.mType==ptr && out.mObj!=&target && *Ptr::FromRef(out)==target);
        out.Delete();
        reinterpret_cast<RRef* (*)(RRef*,void*)>(ptr->mFuncs[3])(&out,&copy);
        Check(out.mType==ptr && out.mObj==&copy && copy==target);
    }
    void Save(FILE* f) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(f,[](FILE*){}));
        Kore::LuaArchive session(a,L);
        a.Write(empty.GetClass(),&empty,nullptr);
        a.Write(live.GetClass(),&live,nullptr);
        auto* luaType=RTYPE_Of<LuaObject>();
        LuaObject nil;
        for (int i=0;i<4;++i) a.Write(luaType,&nil,nullptr);
        Check(!lua_gettop(L) && !a.mResets);
    }
    void Load(FILE* f) {
        BinaryReadArchive a(std::shared_ptr<FILE>(f,[](FILE*){}));
        Kore::LuaArchive session(a,L);
        // Reusing an object must invalidate outstanding native aliases
        // when the incoming holder is empty.
        lua_newtable(L);
        Check(empty.Attach(LuaObject(L,-1)));
        lua_pop(L,1);
        auto alias=empty.Holder();
        a.Read(empty.GetClass(),&empty,nullptr);
        Check(alias.Push() && !CScriptObject::Find(L,-1));
        lua_pop(L,1);
        a.Read(live.GetClass(),&live,nullptr);
        LuaObject nil;
        for (int i=0;i<4;++i) a.Read(RTYPE_Of<LuaObject>(),&nil,nullptr);
        Check(!empty.Table().State() && !empty.Holder().State() && !nil.State());
        Check(live.Table().Push() && CScriptObject::Find(L,-1)==&live);
        lua_setglobal(L,"current");
        Check(live.Holder().Push() && CScriptObject::Find(L,-1)==&live);
        lua_pop(L,1);
        Check(!lua_gettop(L));
    }
};
} // namespace scriptobjser

int main(int argc,char** argv) {
    Moho::CScriptObject::RegisterReflection();
    gpg::RTYPE_Register(&typeid(scriptobjser::Object),gpg::RTYPE_Of<Moho::CScriptObject>(),
                        ".?AVCScriptObject@Moho@@");
    return scriptobjser::Run<scriptobjser::Native>(argc>1 ? std::atoi(argv[1]) : 256,"scriptobjser64.tmp");
}
