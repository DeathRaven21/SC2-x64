#include "bvser.h"
#include "vector_unwind.h"
#include "../animkeys_fixture.h"

namespace animkeys {
using bvser32::Word;

// Supply the compiler's local node slot for a failed key construction.
// Return from the rethrow boundary after the node has been released.
__attribute__((naked)) static U __cdecl Cleanup(U,U) {
    asm volatile("pushl %ebp\n\tmovl %esp,%ebp\n\tsubl $20,%esp\n\t"
                 "movl 8(%ebp),%eax\n\tmovl %eax,-20(%ebp)\n\tcall *12(%ebp)\n\tud2");
}
__attribute__((naked)) static void __stdcall Rethrow(U,U) {
    asm volatile("movl 4(%esp),%edx\n\torl 8(%esp),%edx\n\txorl %eax,%eax\n\t"
                 "testl %edx,%edx\n\tsetz %al\n\tleave\n\tret");
}
struct Original {
    U tree[4]{},m=P(tree);
    U pack=1,raw=2;
    static void Init() {
        bvser32::Redirect();
        vector32::Cleanup(0x71d8a0,{0x71d90d});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(Rethrow));
        Check(Cleanup(Call(0x71db80,{0,1}),0x71d90d)==1);
    }
    Original() { Call(0x71c610,{0,0,0,0,m},{0}); }
    ~Original() {
        Call(anires::sequence%2?0x71c640:0x71caa0,{m});
        Check(!tree[1] && !tree[2]);
    }
    U Size() const { return tree[2]; }
    U Head() const { return tree[1]; }
    U At(U index) const {
        U it=Word(Head());
        for (U i=0;i<index;++i) Call(0x71d410,{0,0,P(&it)});
        return it;
    }
    void Strings(const std::string& text,U count) {
        U a=~0u,b=~0u,c=0,view=~0u;
        U src=P(text.c_str());
        Check(Call(0x71bea0,{src,P(&a)},{count})==P(&a));
        Check(Call(0x71be40,{P(&a),P(&b)})==P(&b));
        Check(Call(0x71be90,{src,P(&c)})==P(&c));
        Check(!b || b!=a);
        Check(Call(0x71be60,{P(&a)})==a);
        Call(0x71be70,{P(&view),P(&b)});
        Check(view==b && (Call(0x71be80,{a,P(&b)})&255));
        Bytes(reinterpret_cast<const char*>(a),count?count:U(std::strlen(text.c_str())));
        Bytes(reinterpret_cast<const char*>(b),b?U(std::strlen(reinterpret_cast<const char*>(b))):0);
        Bytes(reinterpret_cast<const char*>(c),U(std::strlen(text.c_str())));
        for (auto* p:{&a,&b,&c}) Call(0x71cbe0,{P(p)});
    }
    void Add(const std::string& name,U mode,U payload) {
        U old=Size(),input[7]{P(name.c_str())},out[2]{};
        for (U i=1;i<7;++i) input[i]=~0u;
        Check(Call(0x71c4c0,{0,0,0,0,P(input+1)})==P(input+1));
        for (U i=1;i<7;++i) Check(!input[i]);
        if (!mode) Call(0x71c670,{},{m,P(input)});
        else {
            for (U i=0;i<2;++i) {
                U kind=payload%3;payload/=3;
                if (kind) Call(kind==1?0x71c4f0:0x71c510,{i,0,0,0,P(input+1)},{kind==1?P(&pack):P(&raw)});
                Check((Call(0x71c550,{i,0,P(input+1)})&255)==bool(kind));
            }
            if (mode==1) {
                Check(Call(0x71cf60,{},{m,P(out),P(input)})==P(out));
                Check((out[1]&255)==(Size()-old));
            } else {
                U hint=mode==2?Word(Head()):mode==3?Head():At(Size()/2);
                Check(Call(0x71cc70,{m,0,0,0,P(out)},{hint,P(input)})==P(out));
            }
            Check(!Word(out[0]+12) || Word(out[0]+12)!=input[0]);
        }
        U slots=Call(0x71c8f0,{0,0,0,0,m,P(input)});
        Check(slots && (!mode || slots==out[0]+16));
        Check(Call(0x71c910,{0,0,0,0,m,P(input)})==slots);
        std::printf("%u%u%u",Size()-old,Word(slots),Word(slots+12));
    }
    void Erase(U begin,U end) {
        U result=0,next=At(end),size=Size();
        Check(Call(0x71d080,{0,0,0,0,m,P(&result)},{At(begin),next})==P(&result));
        Check(result==next && result==At(begin) && Size()==size-(end-begin));
    }
    void Trace() const {
        U h=Head(),it=Word(h),root=Word(h+4);
        if (Size()) {
            Check(Call(0x71d7e0,{root})==it && Call(0x71da20,{root})==Word(h+8));
            if (Word(root+8)!=h) {
                U right=Word(root+8);
                Call(0x71d790,{0,root},{m});
                Check(Word(h+4)==right && Word(right)==root);
                Call(0x71d810,{0,right},{m});
                Check(Word(h+4)==root && Word(root+8)==right);
            }
        }
        std::printf(" %u:",Size());
        U previous=h;
        for (U i=0;i<Size();++i) {
            Check(it!=h);
            const char* key=reinterpret_cast<const char*>(Word(it+12));
            Name(key?key:"");
            for (U p:{it+16,it+28}) {
                Check(Word(p+4)==(Word(p)==1?P(&pack):0));
                Check(Word(p+8)==(Word(p)==2?P(&raw):0));
                std::printf("%u",Word(p));
            }
            if (i) {
                U before=it;
                Call(0x71d960,{0,0,P(&before)});
                Check(before==previous);
            }
            previous=it;
            Call(0x71d410,{0,0,P(&it)});
        }
        Check(it==h && previous==Word(h+8));
        std::printf(" ");
    }
};
} // namespace animkeys

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return animkeys::Cases<animkeys::Original>(argc,argv);
}
