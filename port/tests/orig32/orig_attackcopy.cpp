#include "vector_length.h"
#include "vector_unwind.h"
#include "bvser.h"
#include "../attackcopy_fixture.h"

namespace attackcopy {
using bvser32::Word;
// Both copy catches find the destination in the first argument. The
// fixture intercepts their rethrow only after the destination was released.
__attribute__((naked)) static U __cdecl Cleanup(U,U) {
    __asm__ volatile("pushl %ebp\n\tmovl %esp,%ebp\n\tpushl %esi\n\tcall *12(%ebp)\n\tud2");
}
__attribute__((naked)) static void __stdcall Rethrow(U,U) {
    __asm__ volatile("movl 4(%esp),%edx\n\torl 8(%esp),%edx\n\txorl %eax,%eax\n\t"
                     "testl %edx,%edx\n\tsetz %al\n\tmovl -4(%ebp),%esi\n\tleave\n\tret");
}
struct Vector {
    U tag=0,first=0,last=0,limit=0;
    U Size() const { return (last-first)/4; }
    U Capacity() const { return (limit-first)/4; }
    void Show() {
        std::printf(" %u/%u ",Size(),Capacity());
        for (U p=first;p!=last;p+=4) std::putchar(int('0'+Word(p)));
    }
};
struct Original {
    Original() {
        vector32::Cleanup(0x69e060,{0x69e109});
        vector32::Cleanup(0x69e210,{0x69e2b9});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(Rethrow));
    }
    void Entities(Sample s) {
        Vector targets;
        for (U j=0;j<=s.Size();++j) {
            U entry=s.Pick(j);
            Call(0x699380,{0,0,P(&targets),0,0,P(&entry)});
        }
        targets.Show();
        Call(0x69a240,{0,0,0,0,P(&targets)});
    }
    void List(Sample s,bool task) {
        U data[24]{},copy[24]{};
        U count=s.Size(),start=P(data),end=P(data+count),out=P(copy),finish=P(copy+count);
        for (U j=0;j<count;++j) data[j]=s.Pick(j);
        Vector src{0,start,end,end},dest{},twin{};
        U first=0;
        Call(0x69a8f0,{P(&first),P(&src)});
        Check(first==start);
        Check(Call(task?0x69e210:0x69e060,{},{P(&twin),P(&src)})==P(&twin));
        twin.Show();
        if (s.Capacity()) {
            dest.first=Call(0xefe00e,{},{s.Capacity()*4});
            dest.last=dest.first+s.Old()*4;dest.limit=dest.first+s.Capacity()*4;
        }
        U assign=task?0x69e2d0:0x69e120;
        Check(Call(assign,{},{P(&dest),P(&src)})==P(&dest));
        Check(Call(assign,{},{P(&dest),P(&dest)})==P(&dest));
        dest.Show();
        auto verify=[&] {
            Check(!std::memcmp(data,copy,count*4));
            std::memset(copy,0xa5,sizeof copy);
        };
        Check(Call(task?0x69d650:0x69d600,{end,0,out,0,0,start})==finish);verify();
        Check(Call(task?0x69f5d0:0x69f570,{end,0,out,0,0,start})==finish);verify();
        Check(Call(0x69ef80,{count,start},{out,finish})==finish);verify();
        Check(Call(0x69fd10,{},{start,end,out})==finish);verify();
        Check(Call(0x69fdf0,{count,start,0,0,out})==out);verify();
        U p=twin.first;
        Call(task?0x69d5c0:0x69d5a0,{0,P(&twin),P(&dest)});
        Check(dest.first==p);
        Check(Cleanup(P(&dest),task?0x69e2b9:0x69e109)==1);
        Check(!dest.first && !dest.last && !dest.limit);
        Call(task?0x699d90:0x699c40,{0,0,0,0,P(&twin)});
    }
    void Finish() {
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(0x69b340);
        Check(vector32::captured);
    }
};
} // namespace attackcopy

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return attackcopy::Cases<attackcopy::Original>(argc>1 ? std::atoi(argv[1]):512);
}
