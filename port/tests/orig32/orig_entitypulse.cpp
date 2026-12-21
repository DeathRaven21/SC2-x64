#include "bvser.h"
#include "../entitypulse_fixture.h"

namespace pulse {
using bvser32::Word;
struct Original {
    U sim[0xb70/4]{},table[25]{},owner[0x2d0/4]{},parent[0x2d0/4]{};
    U e=P(owner),dirty=P(sim)+0xae8;
    U motors[3][2]{},methods[3]{},installed=0;
    U thread[7]{},stage[4]{};
    U scroll[11]{0,1,1,0,0,0,0,0,0,200,0};
    U controller[5]{P(owner),0,P(scroll),P(scroll+11),P(scroll+11)};
    const Case& data;
    static inline Original* self;
    static void __thiscall Attach(U m,U p) {
        Check(p==self->e && Word(p+0x2a8)==m);
        Event('a',Word(m+4));
    }
    static void __thiscall Tick(U m,U p) { Check(p==self->e);Event('t',Word(m+4)); }
    static U __thiscall Delete(U m,U free) { Check(free==1);Event('d',Word(m+4));return m; }
    static Pose* __thiscall World(U p,Pose* out,int bone) {
        Check(p==P(self->parent));
        Event('w',bone);
        *out=self->data.parent;
        return out;
    }
    static Pose* __thiscall Local(U p,Pose* out,int bone) {
        Check(p==self->e);
        Event('l',bone);
        *out=self->data.local;
        return out;
    }
    explicit Original(const Case& c) : data(c) {
        self=this;
        owner[0]=parent[0]=P(table);
        table[21]=P(reinterpret_cast<void*>(World));
        table[22]=P(reinterpret_cast<void*>(Local));
        table[23]=0x760590;
        table[24]=0x7605c0;
        methods[0]=P(reinterpret_cast<void*>(Attach));
        methods[1]=P(reinterpret_cast<void*>(Tick));
        methods[2]=P(reinterpret_cast<void*>(Delete));
        Word(e+0x1a4)=P(sim);
        Word(e+0x1d0)=~0u;
        Word(e+0x1ac)=Word(e+0x1cc)=Bits(1.f);
        Word(e+0x60)=Word(e+0x64)=e+0x60;
        Word(dirty)=Word(dirty+4)=dirty;
        Word(e+0x40)=c.thread ? P(thread):0;
        std::memcpy(owner+0x1fc/4,&c.offset,sizeof c.offset);
    }
    ~Original() {
        if (auto* p=reinterpret_cast<U*>(Word(e+0x2a8))) Delete(P(p),1);
        if (Word(e+0x27c)) Call(0xbbc8a0,{},{Word(e+0x27c)});
        if (sim[0xa8c/4]) Call(0xbbc8a0,{},{sim[0xa8c/4]});
    }
    void Execute(const Step& s) {
        sim[0x920/4]=s.tick;
        parent[0x1d0/4]=Word(e+0x1d0)+(s.sameTick?0:1);
        Word(e+0x1ec)=s.parent ? P(parent)+4:0;
        Word(e+0x1f4)=s.first;
        Word(e+0x1f8)=s.second;
        Word(e+0x248)=s.scroller ? P(controller):0;
        stage[0]=stage[1]=P(stage);
        stage[2]=stage[3]=P(stage+2);
        thread[3]=P(stage);
        thread[5]=13;
        thread[6]=s.waiting;
        auto* head=stage+(s.waiting?2:0);
        thread[0]=thread[1]=P(head);
        head[0]=head[1]=P(thread);
        if (s.install) {
            auto* m=motors[installed++];
            m[0]=P(methods);m[1]=s.tick;
            U ptr=P(m);
            Call(0x7605c0,{0,e},{P(&ptr)});
            Check(!ptr && Word(e+0x2a8)==P(m));
        }
        int result=int(Call(0x760290,{0,e+0x34}));
        Pose output;
        std::memcpy(&output,owner+0x1ac/4,sizeof output);
        head=stage+(thread[6]?2:0);
        Check(thread[1]==P(head) && head[0]==P(thread));
        State(result,Word(e+0x1d0),scroll[9],thread[5],thread[6],
              Word(e+0x64)!=e+0x60,output,floats::FromBits(Word(e+0x1cc)));
    }
    void Lights(const Case& c) {
        for (U i=0;i<c.id%11;++i) {
            Call(0x760020,{P(c.lights+i)},{e});
            Call(0x68cb60,{P(c.lights+i)},{P(sim)});
        }
        Check(sim[0xa90/4]-sim[0xa8c/4]==c.id%11*sizeof(Lamp));
        if (c.id%11)
            Check(!std::memcmp(reinterpret_cast<void*>(sim[0xa8c/4]),
                               reinterpret_cast<void*>(Word(e+0x27c)),c.id%11*sizeof(Lamp)));
        Check(Word(e+0x280)-Word(e+0x27c)==c.id%11*sizeof(Lamp));
        for (U p=Word(e+0x27c);p!=Word(e+0x280);p+=sizeof(Lamp)) {
            Lamp lamp;
            std::memcpy(&lamp,reinterpret_cast<const void*>(p),sizeof lamp);
            Print(lamp);
        }
    }
};
} // namespace pulse
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return pulse::Run<pulse::Original>(argc,argv);
}
