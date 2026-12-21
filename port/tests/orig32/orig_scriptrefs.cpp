#include "script_task.h"
#include "../scriptrefs_fixture.h"

namespace scriptrefs {
using bvser32::Word;
struct Original {
    script32::State vm;
    U state=vm.Get(),head=Word(state)+0x134,old=Word(head);
    U meta[3][5]{};
    void Create(U i) {
        U v=P(meta[i]);
        Check(Call(0x6f8970,{0,0x1577d2c},{v,P(vm.wrapper)})==v);
        Check(Word(head)==v && vm.Top()==1);
        std::printf("%d ",vm.Top());
        Call(0xecf870,{},{state,P("meta")});
        Call(0x4267e0,{0,v});
        Call(0x4709a0,{},{state,U(-10002)});
        Check(!vm.Run(table));
    }
    void Release(U i) {
        U v=P(meta[i]);
        Call(0x6f8fd0,{v});Call(0x6f8fd0,{v});
        Check(!Word(v));
        U previous=0;
        for (U j=3;j;--j) if (meta[j-1][0]) {
            U item=P(meta[j-1]);
            Check(Word(previous?previous+12:head)==item && Word(item+16)==previous);
            previous=item;
        }
        Check(Word(previous?previous+12:head)==old);
        std::printf("%u ",i);
    }
    void DropTask(bool callback) {
        Call(0x426690,{},{state,1});
        U storage[0xb8/4]{},p=P(storage),weak[2]{};
        Check(Call(0x6f7400,{},{p})==p);
        Check(!vm.Run(callback?instance:"instance={}"));
        scripttask32::Attach(vm,p+0x30,"instance");
        Call(0x6f8a00,{P(weak),p});
        Check(weak[0]==p+0x34 && Word(Word(p+0x30)+8)==0x6f9540);
        Call(0x6f9540,{0,p+0x30},{0});
        Check(!weak[0] && (!callback || !vm.Run("assert(calls==1)")));
        std::printf("%u %d",U(callback),vm.Top());
    }
};
} // namespace scriptrefs
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    int result=scriptrefs::Cases<scriptrefs::Original>(argc,argv);
    scripttask32::Finish();
    return result;
}
