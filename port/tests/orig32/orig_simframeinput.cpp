#include "platoon.h"
#include "entity_catch.h"
#include "../simframeinput_fixture.h"

namespace simframeinput {
using bvser32::Word;

// Stop immediately before allocating the frame. This reports the flag
// consumed by entity, command and research publication at 0x87ab2d.
static __attribute__((naked)) void FinishInput() {
    asm volatile("movzbl -0x24(%ebp),%eax\n\t"
                 "movl -0xc(%ebp),%ecx\n\tmovl %ecx,%fs:0\n\t"
                 "leal -0x94(%ebp),%esp\n\tpopl %edi\n\tpopl %esi\n\tpopl %ebx\n\t"
                 "leave\n\tret $12");
}
struct Original {
    script32::State vm;
    U state[0xb70/4]{},sim=P(state),side[armies][0x308/4]{},ptr[armies]{};
    Original() {
        blueprint32::Run(vm,init);
        Call(0xb7f3f0,{sim+0x58});
        Call(0x873510,{sim+0xb18});
        Word(sim+0x8dc)=P(vm.wrapper);
        Word(sim+0x938)=P(ptr);Word(sim+0x93c)=P(ptr+armies);
        for (U j=0;j<armies;++j) {
            U a=ptr[j]=P(side[j]);
            Word(a)=0x137c9bc;Word(a+8)=j;Word(a+0x268)=sim;
            Word(a+0x174+24)=15;
            Call(0x402ec0,{0,a+0x100});
            for (U k=0;k<armies;++k) {
                U pos[3]{};
                Call(0x404650,{0,0,0,0,k,P(pos)},{a+0x100});
            }
        }
        U frame[40]{};
        Check(Word(0x14d9074+12)==1 && Word(0x14d9060+16)==0x14d9050);
        Check(Word(0x14d9050+12)==0x87a62a);
        Check(entitycatch32::InvokeCatch(0x87a62a,P(frame+40))==0x87a630);
    }
    ~Original() {
        for (auto a:ptr) {
            Call(0x402df0,{0,a+0x100});
            Call(0x4034a0,{0,a+0x174});
        }
        Call(0x8696d0,{0,0,0,0,sim+0xb18});
    }
    void Trial(Sample s) {
        blueprint32::Run(vm,"result=''");
        for (U j=0;j<armies;++j) {
            platoon32::Assign(ptr[j]+0x174,s.Human(j)?"hUMAN":"AI");
            Word(ptr[j]+0x1e8)=s.Out(j);
        }
        Word(sim+0xb18)=U(s.Old());
        Word(sim+0x9e0)=U(s.Viewer());
        U input[16]{},result=0;
        Call(0x873510,{P(input)});
        input[0]=U(s.Focus());input[5]=s.Flag();
        for (U k=0;k<s.Selection();++k) {
            U pos[3]{};
            Call(0x404650,{0,0,0,0,7+131*k,P(pos)},{P(input+8)});
        }
        U changed=Call(0x87a3c0,{},{sim,P(&result),P(input)});
        Check(!result && !vm.Top());
        Report(changed,Word(sim+0xb18),Word(sim+0x9e0),Word(sim+0xb2c)&255,
               Call(0x4012e0,{},{sim+0xb38}),aibrain32::Result(vm));
        Call(0x8696d0,{0,0,0,0,P(input)});
    }
};
} // namespace simframeinput
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    HookJump(0x87a659,reinterpret_cast<void*>(simframeinput::FinishInput));
    return simframeinput::Cases<simframeinput::Original>(argc,argv);
}
