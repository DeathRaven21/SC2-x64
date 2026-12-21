#include "command_queue.h"
#include "navigation_agent.h"
#include "../unitcleanup_fixture.h"

namespace cleanup {
using bvser32::Word;
using nav32::Byte;
constexpr U offset[FieldCount]={0x848,0x864,0x858,0x85c,0x860,0x84c,0x850,0x854,0x75c,0x760,0x764,0x768};
struct Part {
    U* vt;
    U unit,index;
    static U __thiscall Release(Part* self,U flags) {
        Check(!Word(self->unit+offset[self->index]) && flags==1);
        Show(0x100+self->index);
        return P(self);
    }
    static void __thiscall Destroy(Part* self) {
        Check(!Byte(self->unit+0x9b1));Show(0x200);
    }
    static void __thiscall Detach(Part* self) {
        Check(Word(self->unit+0x854)==P(self));Show(0x201);
    }
    static U* Methods() {
        static U vt[]={P(reinterpret_cast<void*>(Release)),P(reinterpret_cast<void*>(Destroy)),
                       P(reinterpret_cast<void*>(Detach))};
        return vt;
    }
};
struct Original {
    unit32::Unit actor;
    cmdlist32::Command cmd[3];
    Part parts[8]{};
    U u=actor.Obj(),bp[0x900/4]{0x135aef0},sim[0x950/4]{},manager=0;
    Original(U mask,bool remove) {
        Call(0xb428a0,{0,0,0,0,P(&manager)});
        Word(u+0x19c)=P(bp);Word(u+0x1ac)=P(sim);Word(P(sim)+0x930)=P(&manager);
        Byte(P(bp)+0x886)=remove;Byte(u+0x9b1)=1;
        for (U i=0;i<8;++i) if (mask>>i&1) {
            parts[i]={Part::Methods(),u,i};Word(u+offset[i])=P(parts+i);
        }
        for (U i=0;i<3;++i) if (mask>>(Queue+i)&1) {
            U p=Call(0xefe00e,{},{i==2?20u:44u});
            if (i==2) Call(0x794d80,{u,0,0,0,p});
            else Call(0x794c10,{},{p,u});
            Word(u+offset[Queue+i])=p;
            U c=cmd[i].Addr();
            Word(c+0xf8)=Word(c+0xfc)=c+0xf8;
            Word(c+0x100)=Word(c+0x10c)=c+0x110;
            Word(c+0x108)=c+0x120;Word(c+0x110)=u+8;Word(c+0x104)=c+0x114;
            Call(0x7f9f00,{},{i==2?p:p+8,c});
        }
        if (mask>>Agent&1) {
            float direction[]={0,1};
            Word(u+0x768)=Call(0xb42950,{P(&manager)},{Bits(3),Bits(7),P(direction)});
        }
    }
    ~Original() { Call(0xb42900,{0,0,0,0,0,P(&manager)}); }
    void Trace() {
        U mask=0;
        for (U i=0;i<FieldCount;++i) if (Word(u+offset[i])) mask|=1u<<i;
        Show(mask);Show(Byte(u+0x9b1));Show(bool(Word(Word(manager+0x10)+4)));
        for (auto& c:cmd) {
            Show(bool(c.head));Show((Word(c.Addr()+0x104)-Word(c.Addr()+0x100))/4);
        }
    }
    void Stop() { Call(0x79c4f0,{0,0,0,0,u}); }
    void Cleanup() { Call(0x79b240,{u}); }
};
} // namespace cleanup
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();nav32::Redirect();
    return cleanup::Cases<cleanup::Original>(argc,argv);
}
