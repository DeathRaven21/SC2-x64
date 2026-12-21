#include "debug_draw.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../worldtext_fixture.h"

namespace worldtext {
using debugdraw::World;

// Preserve the x86 frame slots used by the four vector cleanup handlers.
// The rethrow boundary returns here after the original has released its range.
__attribute__((naked)) static U __cdecl Cleanup(U,U,U,U,U,U) {
    asm volatile("pushl %ebp\n\tmovl %esp,%ebp\n\tpushl %ebx\n\tpushl %esi\n\tpushl %edi\n\t"
                 "subl $16,%esp\n\tmovl 16(%ebp),%eax\n\tmovl %eax,-20(%ebp)\n\t"
                 "movl 20(%ebp),%eax\n\tmovl %eax,-24(%ebp)\n\t"
                 "movl 24(%ebp),%eax\n\tmovl %eax,-28(%ebp)\n\tcall *28(%ebp)\n\tud2");
}
__attribute__((naked)) static void __stdcall Rethrow(U,U) {
    asm volatile("movl 4(%esp),%edx\n\torl 8(%esp),%edx\n\txorl %eax,%eax\n\t"
                 "testl %edx,%edx\n\tsetz %al\n\tmovl -4(%ebp),%ebx\n\t"
                 "movl -8(%ebp),%esi\n\tmovl -12(%ebp),%edi\n\tleave\n\tret");
}
static void Unwind() {
    vector32::Cleanup(0x731ef0,{0x7320a2,0x732175});
    vector32::Cleanup(0x732e40,{0x732e97});
    vector32::Cleanup(0x733490,{0x7334e6});
    HookJump(0xf0dc2a,reinterpret_cast<void*>(Rethrow));
    auto init=[](World& w) { stats32::Init(w.text,"an allocated world text item"); };
    for (U phase:{0,1,2}) {
        auto* p=reinterpret_cast<World*>(Call(0x732de0,{0,3}));
        if (phase) init(p[2]);
        if (phase==2) { init(p[0]); init(p[1]); }
        Check(Cleanup(P(p),0,0,phase,2,0x7320a2)==1);
    }
    for (U fn:{0x732175,0x732e97,0x7334e6}) {
        World data[3]{};
        debugdraw::Vector<World> v{0,data,data+2,data+3};
        init(data[1]); init(data[2]);
        if (fn==0x732175) Check(Cleanup(P(&v),P(data),0,0,0,fn)==1);
        if (fn==0x732e97) Check(Cleanup(P(data+3),P(data+1),0,0,0,fn)==1);
        if (fn==0x7334e6) Check(Cleanup(0,P(data+3),P(data+1),0,0,fn)==1);
        for (unsigned i:{1,2}) Check(!data[i].text.size && data[i].text.capacity==15);
    }
}
struct Original {
    debugdraw::Queue q{};
    static void Init() { Unwind(); }
    explicit Original(unsigned capacity) {
        if (capacity) {
            auto* start=reinterpret_cast<World*>(Call(0x732de0,{0,capacity}));
            q.world={0,start,start,start+capacity};
        }
    }
    void Append(Vec o,Vec x,Vec y,const char* text,int height,U color) {
        Call(0x7309a0,{0,U(height),P(&o),0,0,P(text)},{P(&q),P(&x),P(&y),color});
    }
    void Insert(unsigned where,unsigned source) {
        World* it=nullptr;
        Call(0x731e10,{0,0,0,0,0,P(&q.world)},
             {P(&it),P(q.world.begin+where),P(q.world.begin+source)});
        Check(it==q.world.begin+where);
    }
    void Show(unsigned size,unsigned n) {
        Check(U(q.world.end-q.world.begin)==size);
        for (auto* p=q.world.begin;p!=q.world.end;++p) Print(*p);
        World copy{};
        U fn=(n&1) ? 0x733310 : 0x733420;
        Call(fn,{0,P(&copy),0,0,0,P(q.world.begin+n%size)});
        Print(copy);
        stats32::Take(copy.text);
        Call(fn);
    }
    void Clear() {
        Call(0x457e00,{0,0,0,0,P(&q)});
        Check(q.world.begin==q.world.end);
    }
    ~Original() { Clear(); std::free(q.world.begin); }
    static void Finish() {
        vector32::LengthError(0x732560);
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(0x732560);
        Check(vector32::captured);
    }
};
} // namespace worldtext
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return worldtext::Run<worldtext::Original>(argc,argv);
}
