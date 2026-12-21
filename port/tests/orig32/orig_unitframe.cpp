#include "sti_snapshot.h"
#include "unit_runtime.h"
#include "../unitframe_fixture.h"

namespace unitframe {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Original {
    U sim[0xb30/4]{},queues[2][12]{},builder[32]{},methods[9]{};
    U targets[8][17]{},links[3][23][2]{},dirty[3]{};
    unit32::Unit owner;
    snaps::Snapshot frame{};
    U s=P(sim),a=P(&frame),e=owner.Entity(),u=owner.Obj();
    sti32::Variable& entity=*reinterpret_cast<sti32::Variable*>(e+0x70);
    unit32::Variable& unit=*reinterpret_cast<unit32::Variable*>(u+0x2f8);
    Original() {
        entity.Init();unit.Init();
        Word(e+0x1a4)=s;
        Word(s+0xb18)=Word(s+0x9e0)=~0u;
        builder[0]=P(methods);
        methods[6]=0x657770;methods[7]=0x657780;methods[8]=0x657ce0;
    }
    ~Original() {
        entity.Drop();unit.Destroy();
        for (U off:{0x48,0x58,0x88}) if (Word(a+off)) Call(0x6213c0,{Word(a+off)});
        frame.Destroy();
    }
    void Trace(unit32::Variable& v) {
        for (U k:{4,9,10}) Show(Byte(P(&v)+0x68+k));
        for (auto& list:v.lists) {
            Show(list.Size());Show(list.Capacity());
            for (U* p=list.begin;p!=list.end;++p) Show(*p);
        }
    }
    void Play(Trial q) {
        Word(e+0x190)=q.Word(0);
        Byte(e+0x1a2)=q.Flag(0);Byte(e+0x1a3)=q.Flag(1);
        Byte(e+0x2cc+0xc)=q.Flag(11);
        for (U j=0;j<3;++j) Word(e+0x2cc+0x10+4*j)=q.Word(110+j);
        for (U k:{4,9,10}) Byte(P(&unit)+0x68+k)=q.Flag(k+12);
        for (U k=0;k<8;++k) targets[k][16]=q.Word(10+k);
        for (U j=0;j<3;++j) {
            for (U k=0;k<q.Cached(j);++k) unit.lists[j].Push(q.Word(50+j*17+k));
            for (U k=0;k<q.Count(j);++k) {
                int pick=q.Pick(j,k);
                links[j][k][0]=pick>=0?P(targets[pick])+4:pick==-1?0:4;
            }
            U obj=j<2?P(queues[j]):P(builder);
            Word(e+(j==0?0x754:j==1?0x758:0x854))=q.Present(j)?obj:0;
            U list=obj+(j<2?0xc:0x60);
            Word(list+4)=P(links[j]);Word(list+8)=Word(list+12)=P(links[j]+q.Count(j));
            dirty[j]=obj+(j<2?0x28:0xa);
            Byte(dirty[j])=q.Dirty(j);
        }
        for (U pass=0;pass<2;++pass) {
            if (pass) Byte(e+0x1a2)=0;
            Call(0x7606c0,{0,e},{a});
            Show(Byte(e+0x1a3));
            for (U p:dirty) Show(Byte(p));
            Trace(unit);
        }
        Show((Word(a+0x4c)-Word(a+0x48))/16);Show((Word(a+0x5c)-Word(a+0x58))/48);
        for (U p=Word(a+0x58);p!=Word(a+0x5c);p+=48) {
            Show(Word(p));Show(Byte(p+0x1c));
            for (U i=0;i<3;++i) Show(Word(p+0x20+4*i));
        }
        Show((Word(a+0x8c)-Word(a+0x88))/4);
        Show(snaps::Size(frame.units));
        for (auto* p=frame.units.begin;p!=frame.units.end;++p) {
            Show(p->id);Show(p->extra);Trace(p->value);
        }
        Show(snaps::Size(frame.entities));
        for (auto* p=frame.entities.begin;p!=frame.entities.end;++p) Show(p->id);
    }
};
} // namespace unitframe
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Call(0x106f570);
    return unitframe::Cases<unitframe::Original>(argc,argv);
}
