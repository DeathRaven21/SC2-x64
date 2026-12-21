#include "materialize.h"
#include "sim_spawn.h"
#include "../unitcreated_fixture.h"

namespace materialize {
// Run the complete Lua creation, build notification, statistics and AI
// assignment block. Release the constructor's copied LuaObject at exit.
static __attribute__((naked)) void Start(U,spawn32::Creation*) {
    asm volatile(
        "pushl %ebp\n\tpushl %esi\n\tpushl %edi\n\tpushl %ebx\n\t"
        "movl 20(%esp),%ebp\n\tmovl 24(%esp),%esi\n\tsubl $0x120,%esp\n\t"
        "xorl %ebx,%ebx\n\tmovl %esi,0x114(%esp)\n\tmovl %ebx,0x18(%esp)\n\t"
        "movl $0x7971cc,%eax\n\tjmp *%eax");
}
static __attribute__((naked)) void End() {
    asm volatile(
        "leal 0xd0(%esp),%ecx\n\tmovl $0x41f710,%eax\n\tcall *%eax\n\t"
        "addl $0x120,%esp\n\tpopl %ebx\n\tpopl %edi\n\tpopl %esi\n\tpopl %ebp\n\tret");
}
struct OriginalCreated : Original {
    using Original::Original;
    void Spawn(U i) {
        Check(!vm.Run(spawnScript));
        if (i%11==1) Check(!vm.Run("actor.OnCreate=nil"));
        if (i%7==4) Check(!vm.Run("actor.OnStartBeingBuilt=false"));
        if (i&256) rules.rogue[0]=1u<<9;
        Word(s+0x8dc)=P(vm.wrapper);
        Word(u+0x31c)=0x1000;
        spawn32::Creation request{};
        request.flag30=i&4;
        request.builder=i%3==1 ? builder.Obj() : 0;
        if (i%5) {
            Call(0x46f8c0,{},{vm.Get(),P("payload")});
            Call(0x46f450,{0,P(request.data)},{P(vm.wrapper),U(-1)});
            Call(0x426690,{},{vm.Get(),1});
        }
        Start(u,&request);
        Call(0x41f710,{0,P(request.data)});
        Show(Byte(u+0x18c)+2*Byte(u+0x18e));
        Show(Word(u+0x31c));
        Check(Word(e+4)==0);
    }
};
} // namespace materialize
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    entitycatch32::CheckHandler(0x1450b78,0x7a5bc4,0x7a5b8c);
    script32::Runtime runtime;
    scripttask32::Setup();
    HookJump(0x9670d0,reinterpret_cast<void*>(materialize::Done));
    HookJump(0x91de10,reinterpret_cast<void*>(materialize::Assign));
    HookJump(0x960bd0,reinterpret_cast<void*>(materialize::Initial));
    HookJump(0x797993,reinterpret_cast<void*>(materialize::End));
    int result=materialize::SpawnCases<materialize::OriginalCreated>(argc,argv);
    scripttask32::Finish();
    return result;
}
