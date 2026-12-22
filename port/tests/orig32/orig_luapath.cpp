#include "blueprint.h"
#include "../luapath_fixture.h"

namespace luapath {
struct Original {
    script32::State vm;
    U root[5]{};
    Original() {
        blueprint32::Run(vm,data);
        blueprint32::Get(P(vm.wrapper),root,"root");
    }
    ~Original() { blueprint32::Release(root); }
    bool Parse(const char* key,float& value) {
        return Call(0xecd340,{},{P(key),P(&value)})!=0;
    }
    std::string Lookup(const char* path) {
        U probe[5]{};
        Check(Call(0xecd3b0,{0,P(root)},{P(probe),P(path)})==P(probe));
        Check(!vm.Top());
        blueprint32::Set(vm.Get(),probe,"probe");
        blueprint32::Release(probe);
        blueprint32::Run(vm,inspect);
        return blueprint32::Result(vm);
    }
};
} // namespace luapath
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return luapath::Run<luapath::Original>(argc,argv);
}
