#include "vector_length.h"
#include "vector_unwind.h"
#include "../aiinputvec_fixture.h"

namespace inputvec {
// Enter each MSVC cleanup with its stack slot populated. The isolated
// host terminates the catch at the null exception/rethrow pair.
__attribute__((naked)) static U __cdecl Cleanup(U,U) {
    __asm__ volatile("pushl %ebp\n\tmovl %esp,%ebp\n\tsubl $24,%esp\n\t"
                     "movl 12(%ebp),%edx\n\tmovl %edx,-20(%ebp)\n\t"
                     "call *8(%ebp)\n\tud2");
}
__attribute__((naked)) static void __stdcall Rethrow(U,U) {
    __asm__ volatile("movl 4(%esp),%edx\n\torl 8(%esp),%edx\n\txorl %eax,%eax\n\t"
                     "testl %edx,%edx\n\tsetz %al\n\tleave\n\tret");
}

struct Original {
    static void Insert(const V* values,U old,U cap,U pos,U n,U source) {
        U start=cap ? Call(0x692110,{0,cap}) : 0;
        if (old) std::memcpy(reinterpret_cast<void*>(start),values,old*12);
        U vector[]{0,start,start+old*12,start+cap*12};
        U fill=source<old ? start+12*source : P(&values[source]);
        U where=start+pos*12,result=0;
        if (n==1) {
            Check(Call(0x691710,{0,0,0,0,0,P(vector)},{P(&result),where,fill})==P(&result));
            Check(result==vector[1]+pos*12);
        } else Call(0x691820,{0,n},{P(vector),where,fill});
        Dump(reinterpret_cast<const V*>(vector[1]),(vector[2]-vector[1])/12,(vector[3]-vector[1])/12,pos);
        if (vector[1]) Call(0xbbc8a0,{},{vector[1]});

        // The apparent references to these neighboring getters cross instruction
        // boundaries or match embedded data. Exercise the loads directly.
        U words[75]{};
        words[74]=floats::Bits(values[0].x);
        words[13]=floats::Bits(values[0].z);
        words[31]=floats::Bits(values[0].y);
        Check(Call(0x68ffa0,{P(words)})==words[74]);
        Check(Call(0x68ffb0,{P(words)})==words[13]);
        Check(Call(0x690000,{P(words)})==words[31]);
        Check(Call(0x692520,{words[31]})==words[31]);
    }
    static void Finish() {
        vector32::Cleanup(0x691820,{0x6919c0,0x6919cc});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(Rethrow));
        Check(Cleanup(0x6919c0,Call(0xefe00e,{},{60}))==1);
        Check(Cleanup(0x6919cc,0)==1);
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(0x691ab0);
        Check(vector32::captured);
    }
};
} // namespace inputvec

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return inputvec::Run<inputvec::Original>(argc>1 ? std::atoi(argv[1]) : 1024);
}
