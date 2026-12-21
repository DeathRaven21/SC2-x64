#include "blueprint.h"
#include "../depositlua_fixture.h"

namespace depositslua {
using namespace blueprint32;
static void __cdecl Log(const char* format,const char* name) {
    std::printf("1 ");
    std::printf(format,name);
    std::printf("\n");
}
struct Original {
    U resources[5]{},sim[0x8d8/4]{},prev;
    script32::State vm;
    Original() {
        Call(0x5e88c0,{},{P(resources)});
        sim[0x8d4/4]=P(resources);
        prev=Call(0xecd710,{},{vm.Get()});
        Call(0xecd720,{},{vm.Get(),P(sim)});
        for (U a:{0x106a9e0,0x107fdf0,0x106aac0}) Call(a);
        const auto* binder=reinterpret_cast<const char* const*>(0x18d3964);
        std::printf("%s %s %s\n",binder[2],binder[1],binder[3]);
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
    }
    ~Original() {
        Call(0xecd720,{},{vm.Get(),prev});
        Call(0x5e8900,{0,P(resources)});
    }
    void Run(const std::string& s) { blueprint32::Run(vm,s); }
    void Show(U n) {
        Check(resources[3]-resources[2]==20*(n+1));
        auto p=reinterpret_cast<int*>(resources[2])+5*n;
        std::printf("%d %d %d %d %d\n",p[0],p[1],p[2],p[3],p[4]);
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(depositslua::Log));
    return depositslua::Run<depositslua::Original>(argc,argv);
}
