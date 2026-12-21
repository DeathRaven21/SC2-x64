#include "vector_length.h"
#include "vector_unwind.h"
#include "ref_view.h"
#include "bvser.h"
#include "../abilitylists_fixture.h"

namespace abilitylists {
using bvser32::Word;

// The original catches release the vector at [ebp+8] or a constructed
// subrange. Run their cleanup on real lists and stop at the null rethrow.
__attribute__((naked)) static U __cdecl Cleanup(U,U,U,U,U,U) {
    __asm__ volatile("pushl %ebp\n\tmovl %esp,%ebp\n\tpushl %ebx\n\tpushl %esi\n\tpushl %edi\n\t"
                     "subl $48,%esp\n\tmovl 24(%ebp),%eax\n\tmovl %eax,-20(%ebp)\n\t"
                     "movl 28(%ebp),%eax\n\tmovl %eax,-24(%ebp)\n\tcall *20(%ebp)\n\tud2");
}
__attribute__((naked)) static void __stdcall Rethrow(U,U) {
    __asm__ volatile("movl 4(%esp),%edx\n\torl 8(%esp),%edx\n\txorl %eax,%eax\n\t"
                     "testl %edx,%edx\n\tsetz %al\n\tmovl -4(%ebp),%ebx\n\t"
                     "movl -8(%ebp),%esi\n\tmovl -12(%ebp),%edi\n\tleave\n\tret");
}

struct Slots {
    U unused=0,first=0,end=0,limit=0;
    void Allocate(U kind,U n) {
        if (!n) return;
        constexpr U fn[]{0x6b3ce0,0x6b3e90,0x6b40c0};
        Check(Call(fn[kind],{n,0,0,0,n,P(this)})&255);
        Check(first==end && limit-first==(kind?32:8)*n);
    }
    void Drop(U kind) {
        constexpr U fn[]{0x6b3d20,0x6b3040,0x6b4130};
        Call(fn[kind],{0,0,0,0,P(this)});
        Check(!first && !end && !limit);
    }
    U Find(U p,U offset) const {
        if (p>=first && p<end) {
            Check(!((p-first)%8));
            return offset+(p-first)/8;
        }
        return ~0u;
    }
};
struct Original {
    U heads[4]{},value[8]{};

    static void Setup() {
        bvser32::Redirect();
        vector32::Cleanup(0x6b4ca0,{0x6b4d79});
        vector32::Cleanup(0x6b5830,{0x6b59ab,0x6b5a7b});
        vector32::Cleanup(0x6b7b70,{0x6b7c19});
        vector32::Cleanup(0x6b7d60,{0x6b7de1});
        vector32::Cleanup(0x6b7f30,{0x6b7fb1});
        vector32::Cleanup(0x6b9fd0,{0x6ba045});
        vector32::Cleanup(0x6ba140,{0x6ba1b5});
        vector32::Cleanup(0x6ba1f0,{0x6ba25f});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(Rethrow));
    }
    void Init(U kind,U dst,const Sample& d,U i) {
        if (!kind) {
            U k=d.Owner(i);
            Word(dst)=k<4?P(heads+k):0;
            Word(dst+4)=k<4?heads[k]:0;
            if (k<4) heads[k]=dst;
        } else {
            auto name=Name(d.id,i);
            reftest::Text str;
            str.assign(name.data(),name.size());
            // Both state lists begin with the same 28-byte string and flag.
            Word(dst+20)=0;
            Word(dst+24)=15;
            Call(0x405db0,{0,dst},{P(&str),0,~0u});
            Word(dst+28)=Enabled(d.id,i);
        }
    }
    void Dump(U kind,const Slots& a,const Slots& b={}) const {
        U stride=kind?32:8;
        for (auto* x:{&a,&b}) {
            std::printf(" %u:",(x->end-x->first)/stride);
            if (kind) for (U p=x->first;p!=x->end;p+=32) {
                auto& str=*reinterpret_cast<reftest::Text*>(p);
                Label(std::string(reftest::Data(str),str.size),Word(p+28)&255);
            }
        }
        if (!kind) for (auto& head:heads) {
            std::putchar('/');
            U n=0;
            for (U link=head;link;link=Word(link+4)) {
                Check(++n<64 && Word(link)==P(&head));
                U i=a.Find(link,0);
                if (i==~0u) i=b.Find(link,(a.end-a.first)/8);
                if (link==P(value)) i=63;
                Member(i);
            }
        }
    }
    void ExerciseType(U kind,const Sample& d) {
        constexpr U inserts[]{0x6b4e60,0x6b53e0,0x6b5830};
        constexpr U copy[]{0x6b7b70,0x6b7d60,0x6b7f30};
        constexpr U cleanup[]{0x6b7c19,0x6b7de1,0x6b7fb1};
        constexpr U assign[]{0x6b7c30,0x6b7e00,0x6b7fd0};
        constexpr U swap[]{0x6b76c0,0x6b7710,0x6b7760};
        Slots a,b;
        U stride=kind?32:8;
        a.Allocate(kind,d.capacity);
        for (U j=0;j<d.size;++j,a.end+=stride) Init(kind,a.end,d,j);
        Init(kind,P(value),d,13);
        U fill=d.index==~0u?P(value):a.first+d.index*stride;
        Call(inserts[kind],{},{P(&a),a.first+d.at*stride,d.n,fill});
        Check(a.end-a.first==stride*(d.size+d.n));
        Dump(kind,a);
        U dst=kind?Call(copy[kind],{0,P(&a)},{P(&b)}):Call(copy[kind],{},{P(&b),P(&a)});
        Check(dst==P(&b) && b.limit==b.end);
        Dump(kind,a,b);
        Check(Cleanup(P(&b),0,0,cleanup[kind],0,0)==1 && !b.first && !b.end && !b.limit);
        Dump(kind,a);
        b.Allocate(kind,d.room);
        for (U j=0;j<d.other;++j,b.end+=stride) Init(kind,b.end,d,j+18);
        for (U out:{P(&a),P(&b)}) Check(Call(assign[kind],{out,0,0,0,out},{P(&a)})==out);
        Dump(kind,a,b);
        Call(swap[kind],{P(&a),0,P(&b)});
        if (kind==2 && b.end-b.first>32)
            Check(Call(0x6b8f70,{},{b.first,b.end-32,b.end,0})==b.first+32);
        Dump(kind,a,b);
        a.Drop(kind);
        b.Drop(kind);
        if (!kind) {
            Call(0x6b3350,{0,P(value)});
            for (auto head:heads) Check(!head);
        } else {
            U temp[8]{};
            Call(kind==1?0x6b9be0:0x6b9c70,{0,0,0,0,P(temp),P(value)});
            Check(temp[5]==value[5] && (temp[7]&255)==(value[7]&255));
            Call(kind==1?0x6b9c40:0x6b1f90,{0,0,0,0,P(temp)});
            Call(kind==1?0x6b9410:0x6b1f90,{0,0,0,0,P(value)});
        }
    }
    void Exercise(const Sample& d) {
        for (U k=0;k<3;++k) ExerciseType(k,d);
    }
    static void Finish() {
        Check(Cleanup(0,0,0,0x6b4d79,Call(0xefe00e,{},{48}),0)==1);
        Original test;
        Sample d(16);
        // Supply one prefix element and two inserted elements at rollback.
        Slots a;
        a.Allocate(2,3);
        for (U i=0;i<3;++i) test.Init(2,a.first+32*i,d,i);
        Check(Cleanup(a.first,0,2,0x6b59ab,2,1)==1);
        U buffer[24]{};
        U p=P(buffer);
        for (U catchPc:{0x6ba045,0x6ba1b5,0x6ba25f,0x6b5a7b}) {
            U start=catchPc==0x6b5a7b?p+32:p;
            for (U it=start;it<p+96;it+=32) test.Init(catchPc==0x6ba045?1:2,it,d,0);
            a.end=p+64;
            if (catchPc==0x6b5a7b) Check(Cleanup(P(&a),p,1,catchPc,0,0)==1);
            else Check(Cleanup(0,p+96,p+96,catchPc,p,0)==1);
            for (U it=start;it<p+96;it+=32) Check(Word(it+20)==0 && Word(it+24)==15);
        }
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        for (U fn:{0x6b41a0,0x6b5150,0x6b56c0}) {
            vector32::captured=false;
            Call(fn);
            Check(vector32::captured);
        }
    }
};
} // namespace abilitylists

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return abilitylists::Run<abilitylists::Original>(argc,argv);
}