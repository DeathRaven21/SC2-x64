#include "vector_unwind.h"
#include "unit_runtime.h"
#include "../attacklinks_fixture.h"

namespace attacklinks {
using bvser32::Word;

// Enter the original catch with the destination vector in [ebp+8].
// Stop on its null exception/rethrow pair, preserving the caller's ESI.
__attribute__((naked)) static U __cdecl Cleanup(U) {
    __asm__ volatile("pushl %ebp\n\tmovl %esp,%ebp\n\tpushl %esi\n\t"
                     "movl $0x6995e9,%eax\n\tcall *%eax\n\tud2");
}
__attribute__((naked)) static void __stdcall Rethrow(U,U) {
    __asm__ volatile("movl 4(%esp),%edx\n\torl 8(%esp),%edx\n\txorl %eax,%eax\n\t"
                     "testl %edx,%edx\n\tsetz %al\n\tmovl -4(%ebp),%esi\n\tleave\n\tret");
}
struct Original {
    unit32::Entity targets[3];
    U links[count][2]{};
    static void Init() {
        vector32::Cleanup(0x699540,{0x6995e9});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(Rethrow));
    }
    void Set(U i,U dst) { Call(0x664000,{P(links[i]),dst<3 ? targets[dst].Obj():0}); }
    void Copy(U i,U src) { Call(0x6992e0,{P(links[i]),0,P(links[src])}); }
    void Log(U extra=0,U size=0) const {
        for (auto& t:targets) {
            std::putchar('/');
            U k=0;
            for (U p=Word(t.Obj()+4);p;p=Word(p+4)) {
                Check(++k<=count+size && Word(p)==t.Obj()+4);
                U i=p>=extra && p<extra+size*8 ? count+(p-extra)/8:(p-P(links))/8;
                Check(i<count+size);
                Mark(i);
            }
        }
    }
    void Unwind(U n) {
        U src[]{0,P(links),P(links)+n*8,P(links)+count*8},dest[4]{};
        Check(Call(0x699540,{},{P(dest),P(src)})==P(dest));
        Check(dest[2]==dest[1]+8*n && dest[3]==dest[2]);
        Log(dest[1],n);
        Check(Cleanup(P(dest))==1 && !dest[1] && !dest[2] && !dest[3]);
        Log();
    }
    ~Original() { for (U i=0;i<count;++i) Set(i,3); }
};
} // namespace attacklinks

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return attacklinks::Cases<attacklinks::Original>(argc>1 ? std::atoi(argv[1]):512);
}
