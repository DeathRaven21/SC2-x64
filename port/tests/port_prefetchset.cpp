#include "prefetch_native.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace prefetchtest {
static Requests host;
static void Bind() {
    auto* texture=gpg::RTYPE_Of<Moho::RD3DTextureResource>();
    auto* batch=gpg::RTYPE_Of<Moho::SBatchTextureData>();
    for (auto name:{"arbitrary_group_name","models","anims","1","2"}) Moho::RegisterPrefetchType(name,texture);
    Moho::RegisterPrefetchType("anims",batch);
    auto* type=gpg::RTYPE_Of<Moho::CPrefetchSet>();
    auto ref=type->NewRef();
    Check(ref.mType==type && type->mSize==sizeof(Moho::CPrefetchSet));
    Check(static_cast<Moho::CPrefetchSet*>(ref.mObj)->mHandles.empty());
    ref.Delete();
    for (auto& entry:Moho::PrefetchBindings) std::printf("%s[%s]\n",entry.name,entry.help);
}
static std::string Resolve(const char* name,const char* base) {
    return Moho::ResolveResourcePath(name,base);
}
static void Evaluate(const std::string& script) {
    Moho::ScriptState vm;
    Moho::RegisterPrefetchBindings(vm.Get(),host);
    if (vm.Run(script,"@set")) {
        std::fprintf(stderr,"%s\n",lua_tostring(vm.Get(),-1));
        std::abort();
    }
    Check(!lua_gettop(vm.Get()));
}
static void Finish() {
    Moho::ScriptState vm;
    Moho::RegisterPrefetchBindings(vm.Get(),host);
    Check(!vm.Run("local s=CreatePrefetchSet() s:Update({unknown={'x'}}) "
                  "assert(not pcall(s.Reset,{}))","@invalid"));
    Check(made==released);
}
} // namespace prefetchtest
#include "prefetchset_script.inc"
int main(int argc,char** argv) {
    prefetchtest::Run(argc>1 ? std::atoi(argv[1]) : 256);
}
