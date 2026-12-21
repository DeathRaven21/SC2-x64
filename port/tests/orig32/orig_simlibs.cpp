#include "script_state.h"
#include "../simlibs_fixture.h"

namespace simlibs {
using script32::U;
struct VM {
    script32::State vm;
    U L=vm.Get();
    VM() {
        Check(!Call(0xee5640,{},{L}) && !vm.Top());
        Check(!Call(0xee65d0,{},{L}) && !vm.Top());
        auto* words=reinterpret_cast<U*>(*reinterpret_cast<U*>(L));
        for (U offset:{0x138,0x13c,0x148,0x14c}) words[offset/4]=~0u;
        words[0x140/4]|=1;
        Check(!Call(0xee6600,{},{L}) && !vm.Top());
        for (U offset:{0x138,0x13c,0x148,0x14c}) Check(!words[offset/4]);
        Check(!(words[0x140/4]&255));
    }
    void Exec(const char* text) {
        if (!vm.Run(text) && !vm.Top()) return;
        std::fprintf(stderr,"sim library: %s\n",reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
        std::abort();
    }
    static U Read(U address) { return *reinterpret_cast<U*>(address); }
    static void Code(U proto) {
        U count=Read(proto+4),children=Read(proto+0x14);
        Check(count<200 && children<10);
        std::printf(" [%u",count);
        for (U i=0;i<count;++i) std::printf(" %x",Read(Read(proto+8)+i*4));
        std::putchar(']');
        for (U i=0;i<children;++i) Code(Read(Read(proto+0x18)+i*4));
    }
    void Compile(const char* text) {
        Check(!script32::Load(L,text,"@lookup") && vm.Top()==1);
        Code(Read(Read(Read(L+0x20)-4)+8));
        std::putchar('\n');
        Call(0x426690,{},{L,1});
    }
    unsigned State() { return *reinterpret_cast<U*>(*reinterpret_cast<U*>(L)+0x220); }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simlibs::Run<simlibs::VM>(argc,argv);
}
