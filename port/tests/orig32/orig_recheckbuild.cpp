#include "unit_types.h"
#include "command_queue.h"
#include "../recheckbuild_fixture.h"

namespace recheck {
using bvser32::Word;
struct Original {
    U blue[nblue][0x900/4]{},army[0x260/4]{},sim[0xc0/4]{};
    U slots[8]{},rules=P(slots);
    static inline Original* current=nullptr;
    static U __thiscall AtOrdinal(U,int index) {
        Check(U(index)<nblue);
        Number(index);
        return P(current->blue[index]);
    }
    unit32::Unit actor;
    U u=actor.Obj();
    cmdlist32::Command commands[count];
    cmdqueue32::Queue queue{u};
    static void Init() {
        unit32::Register();
        Call(0x1069950);Call(0x1069ef0);
        Check(bvser32::Lookup(0x1539c60));
        Call(0xb661b0);
    }
    void Text(U obj,const std::string& text) {
        Check(text.size()<16);
        Word(obj+0x18)=15;
        Word(obj+0x14)=U(text.size());
        std::memcpy(reinterpret_cast<char*>(obj+4),text.c_str(),text.size()+1);
    }
    void Category(U c,U mask) {
        Word(c)=P(&rules);
        U set=c+8,tmp[3]{};
        Call(0x402ec0,{0,set});
        for (U i=0;i<nblue;++i)
            if (mask&(1u<<i)) Call(0x404650,{0,0,0,0,i,P(tmp)},{set});
    }
    Original(const Trial& t) {
        slots[7]=P(reinterpret_cast<void*>(&AtOrdinal));current=this;
        Call(0xb7f3f0,{P(sim)+0x58});
        for (U i=0;i<nblue;++i) {
            U b=P(blue[i]);
            Word(b)=0x135aef0;Word(b+0x5c)=i;
            Text(b+8,Name(i));
            Text(b+0x5e0,t.next[i]?Name(t.next[i],true):"");
            Text(b+0x634,t.seed[i]?Name(t.seed[i],true):"");
            Category(b+0x578,t.masks[i]);
        }
        Word(u+0x198)=1;Word(u+0x1ac)=P(sim);Word(u+0x19c)=P(blue[0]);
        Word(u+0x1b0)=P(army);Word(u+0x75c)=P(&queue);
        Category(P(army)+0x1c0,t.allowed);
        Category(u+0x698,t.blocked);
        for (U i=0;i<count;++i) {
            U c=P(commands+i);
            Word(c+0x40)=i+100;
            Word(c+0x5c)=P(blue[t.bp[i]]);
            Word(c+0x98)=t.types[i];
            Word(c+0xe4)=1;
            Word(c+0xf8)=Word(c+0xfc)=c+0xf8;
            Word(c+0x100)=Word(c+0x104)=Word(c+0x10c)=c+0x110;
            Word(c+0x108)=c+0x120;
            Call(0x7f4270,{0,~0u,c},{u,P(&queue.values)});
            Word(c+0x148)=0;
        }
        queue.dirty=false;
    }
    void Run(const Trial& t) {
        if (t.cancel) Call(0x7ff600,{0,0,1,0,0,P(commands)});
        else Call(0x7fb390,{},{P(&queue)});
        Number(queue.dirty);Number(Word(u+0x18e)&255);
        for (auto& cmd:commands) {
            U c=P(&cmd);
            Number((Word(c+0x148)>>8)&255);Number((Word(c+0x104)-Word(c+0x100))/4);
        }
        for (U i=0;i<queue.values.Size();++i) Number(Word(queue.values.At(i)+0x40));
    }
};
} // namespace recheck
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return recheck::Cases<recheck::Original>(argc>1?std::atoi(argv[1]):1024);
}
