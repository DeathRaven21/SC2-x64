#include "../src/moho/Blueprint.h"
#include "../src/moho/ScriptState.h"
#include "blueprint_fixture.h"
#include <memory>
extern "C" {
#include <lua.h>
}
namespace blueprint {
using namespace Moho;
static void Check(bool b) { if (!b) std::abort(); }
struct TestBlueprint : RBlueprint {
    using RBlueprint::RBlueprint;
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<RBlueprint>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
};
struct Spec : ISpec {
    int ordinal=0,calls=0,last=0;
    int NextBlueprintOrdinal() override { return ++ordinal; }
    LuaObject GetBlueprint(lua_State* L,int index) override {
        ++calls;
        last=index;
        lua_getglobal(L,"generated");
        LuaObject obj(L,-1);
        lua_pop(L,1);
        return obj;
    }
};
struct Driver {
    ScriptState vm;
    lua_State* L=vm.Get();
    Spec spec;
    std::unique_ptr<TestBlueprint> bp;
    void Metadata() {
        BLUEPRINT_RegisterReflection();
        auto* type=gpg::RTYPE_Of<RBlueprint>();
        gpg::RTYPE_Register(&typeid(TestBlueprint),type,".?AVRBlueprint@Moho@@");
        Check(type->mSize==sizeof(TestBlueprint) && type->mBases.size()==1 &&
              type->mBases[0].mType==gpg::RTYPE_Of<gpg::RObject>());
        std::puts(type->GetName());
        for (auto& f:type->mFields)
            std::printf("%s %s %d %s\n",f.mName,f.mType->GetName(),f.mV,f.mDesc ? f.mDesc : "");
    }
    void Make(const std::string& name) {
        bp=std::make_unique<TestBlueprint>(name,&spec);
        auto ref=gpg::REF_MakeDynamic<RBlueprint>(bp.get());
        Check(ref.mObj==bp.get() && ref.mType==bp->GetClass());
        ref=gpg::REF_MakeDynamic<RBlueprint>(nullptr);
        Check(!ref.mObj && ref.mType==bp->GetClass());
    }
    void Trace() {
        std::printf("%d %s;%s;%s;%d",RBlueprint::InstanceCount(),bp->mBlueprintId.c_str(),
                    bp->mDescription.c_str(),bp->mSource.c_str(),bp->mBlueprintOrdinal);
    }
    void Run(const std::string& src) { Check(!vm.Run(src,"@blueprint") && !lua_gettop(L)); }
    std::string Result() {
        lua_getglobal(L,"result");
        std::string result=lua_tostring(L,-1);
        lua_pop(L,1);
        return result;
    }
    void Load() {
        lua_getglobal(L,"input");
        LuaObject obj(L,-1);
        lua_pop(L,1);
        bp->Load(obj);
        Check(!lua_gettop(L));
    }
    void Fetch() {
        Check(bp->GetLuaObject(L).Push());
        lua_setglobal(L,"value");
        Check(!lua_gettop(L));
        std::printf(" %d,%d",spec.calls,spec.last);
    }
    void Drop(bool) {
        bp.reset();
        Check(!RBlueprint::InstanceCount());
    }
};
} // namespace blueprint
int main(int argc,char** argv) {
    return blueprint::Run<blueprint::Driver>(argc>1 ? std::atoi(argv[1]) : 256);
}
