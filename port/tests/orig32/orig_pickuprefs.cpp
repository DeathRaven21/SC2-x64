#include "vector_length.h"
#include "vector_unwind.h"
#include "bvser.h"
#include "../abilitylists_fixture.h"

namespace pickuprefs {
using namespace abilitylists;
using bvser32::Word;

// The original catches release the vector at [ebp+8] or a constructed
// subrange. Run their cleanup on real lists and stop at the null rethrow.
__attribute__((naked)) static U __cdecl Cleanup(U,U,U,U,U,U,U) {
    __asm__ volatile("pushl %ebp\n\tmovl %esp,%ebp\n\tpushl %ebx\n\tpushl %esi\n\tpushl %edi\n\t"
                     "subl $48,%esp\n\tmovl 24(%ebp),%eax\n\tmovl %eax,-20(%ebp)\n\t"
                     "movl 28(%ebp),%eax\n\tmovl %eax,-24(%ebp)\n\t"
                     "movl 32(%ebp),%eax\n\tmovl %eax,-28(%ebp)\n\tcall *20(%ebp)\n\tud2");
}
__attribute__((naked)) static void __stdcall Rethrow(U,U) {
    __asm__ volatile("movl 4(%esp),%edx\n\torl 8(%esp),%edx\n\txorl %eax,%eax\n\t"
                     "testl %edx,%edx\n\tsetz %al\n\tmovl -4(%ebp),%ebx\n\t"
                     "movl -8(%ebp),%esi\n\tmovl -12(%ebp),%edi\n\tleave\n\tret");
}

struct Slots {
    U tag=0,first=0,end=0,limit=0;
    U Size() const { return (end-first)/12; }
    void Allocate(U n) {
        if (n) Check(Call(0x6fd7a0,{0,0,0,0,n,P(this)})&255);
        Check(first==end && limit-first==12*n);
    }
    void Drop(U fn) {
        Call(fn,{0,0,0,0,P(this)});
        Check(!first && !end && !limit);
    }
    U Find(U p,U offset) const {
        if (p<first || p>=end) return ~0u;
        Check(!((p-first)%12));
        return offset+(p-first)/12;
    }
};

struct Original {
    U heads[4]{},value[3]{};
    static void Setup() {
        bvser32::Redirect();
        for (U f:{0x1074720,0x1074740,0xb661b0}) Call(f);
        vector32::Cleanup(0x6fd980,{0x6fda7a});
        vector32::Cleanup(0x6fdb60,{0x6fdd11,0x6fdde2});
        vector32::Cleanup(0x6fe870,{0x6fe904});
        vector32::LengthError(0x6fde70);
        HookJump(0xf0dc2a,reinterpret_cast<void*>(Rethrow));
    }
    void Init(U dst,const Sample& d,U i) {
        U k=d.Owner(i);
        Word(dst)=k<4?P(heads+k):0;
        Word(dst+4)=k<4?heads[k]:0;
        if (k<4) heads[k]=dst;
        float f=float(d.id*103+i);
        std::memcpy(reinterpret_cast<void*>(dst+8),&f,4);
    }
    void Dump(const Slots& a,const Slots& b={}) const {
        for (auto* x:{&a,&b}) {
            std::printf(" %u:",x->Size());
            for (U p=x->first;p!=x->end;p+=12) {
                float f;std::memcpy(&f,reinterpret_cast<void*>(p+8),4);
                std::printf("%u,",U(f));
            }
        }
        for (auto& head:heads) {
            std::putchar('/');
            U n=0;
            for (U link=head;link;link=Word(link+4)) {
                Check(++n<=a.Size()+b.Size()+1 && Word(link)==P(&head));
                U i=a.Find(link,0);
                if (i==~0u) i=b.Find(link,a.Size());
                if (link==P(value)) i=63;
                Member(i);
            }
        }
    }
    void Exercise(const Sample& d) {
        Slots a,b;
        a.Allocate(d.capacity);
        for (U j=0;j<d.size;++j,a.end+=12) Init(a.end,d,j);
        Init(P(value),d,13);
        U fill=d.index==~0u?P(value):a.first+d.index*12;
        U ref[2]{};
        Check(Call(0x6fe3e0,{fill,0,0,0,P(ref)})==P(ref));
        Check(ref[0]==fill && ref[1]==bvser32::Lookup(0x1549730));
        Call(0x6fdb60,{},{P(&a),a.first+d.at*12,d.n,fill});
        Check(a.Size()==d.size+d.n);
        Dump(a);
        Check(Call(0x6fe870,{},{P(&b),P(&a)})==P(&b) && b.limit==b.end);
        Dump(a,b);
        Check(Cleanup(P(&b),0,0,0x6fe904,0,0,0)==1 && !b.first && !b.end && !b.limit);
        Dump(a);
        b.Allocate(d.room);
        for (U j=0;j<d.other;++j,b.end+=12) Init(b.end,d,j+18);
        for (U out:{P(&a),P(&b)}) Check(Call(0x6fe920,{out},{P(&a)})==out);
        Dump(a,b);
        for (U fn:{0x6fe480,0x6fe730}) {
            Call(fn,{P(&a),0,P(&a)});
            Call(fn,{P(&a),0,P(&b)});
            Dump(a,b);
        }
        Call(0x6fd980,{0,P(&a)},{d.room});
        Dump(a,b);
        Call(0x6fd0a0,{},{P(&a),d.id%19});
        Dump(a,b);
        a.Drop(0x6fd120);b.Drop(0x6fd800);
        Call(0x6fb050,{0,P(value)});
        for (auto head:heads) Check(!head);
    }
    static void Finish() {
        Check(Cleanup(0,0,0,0x6fda7a,Call(0xefe00e,{},{48}),0,0)==1);
        Original test;
        Sample d(3);
        Slots a;
        a.Allocate(3);
        for (U i=0;i<3;++i) test.Init(a.first+12*i,d,i);
        Check(Cleanup(a.first,0,2,0x6fdd11,0,2,1)==1);
        for (auto head:test.heads) Check(!head);
        U buffer[9]{},p=P(buffer);
        a.end=p+24;
        for (U i=1;i<3;++i) test.Init(p+12*i,d,i);
        Check(Cleanup(P(&a),p,1,0x6fdde2,0,0,0)==1);
        for (auto head:test.heads) Check(!head);
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(0x6fde70);Check(vector32::captured);
        Call(0x10a9ca0);Call(0x10a9c40);
    }
};
} // namespace pickuprefs
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return abilitylists::Run<pickuprefs::Original>(argc,argv);
}
