#include "sti_snapshot.h"
#include "unit_runtime.h"
#include "../blipframe_fixture.h"

namespace blipframe {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Original {
    U sim[0xb30/4]{},army[3][4]{},sides[3]{},data[3][13]{};
    alignas(8) U blip[0x770/4]{};
    unit32::Unit source;
    snaps::Snapshot frame{};
    U b=P(blip),a=P(&frame),s=P(sim),refs[3][3]{{0,1,1},{0,1,1},{0,1,1}};
    sti32::Variable& entity=*reinterpret_cast<sti32::Variable*>(b+0x70);
    unit32::Variable& unit=*reinterpret_cast<unit32::Variable*>(b+0x308);
    Original() {
        entity.Init();unit.Init();
        Word(b)=0x136715c;
        Word(b+0x60)=Word(b+0x64)=b+0x60;
        Word(b+0x1a4)=s;
        Word(b+0x75c)=P(data);
        Word(b+0x760)=P(data+3);
        Word(s+0x938)=P(sides);Word(s+0x93c)=P(sides+3);
    }
    ~Original() {
        entity.Drop();unit.Destroy();
        for (U offset:{0x48,0x58,0x88}) if (Word(a+offset)) Call(0x6213c0,{Word(a+offset)});
        frame.Destroy();
    }
    void Share(U p,U index) {
        Word(p)=index+1;Word(p+4)=P(refs[index]);++refs[index][1];
    }
    void Play(Trial q) {
        Word(s+0x9e0)=q.viewer;Word(s+0xb18)=q.Flag(0)?~0u:q.viewer;
        Word(source.Obj()+0x160)=q.Word(3);
        Word(source.Obj()+0x304)=q.Flag(1)?q.mask:0;
        Word(b+0x158)=q.Word(4);
        Byte(b+0x185)=q.Flag(2);
        Word(b+0x314)=7;
        Word(b+0x190)=q.Word(8);
        Byte(b+0x2f0)=q.Flag(3);
        Byte(b+0x1a3)=q.Flag(4);
        if (q.Flag(5)) Word(b+0x2cc)=source.Obj()+4;
        for (U i=0;i<3;++i) {
            sides[i]=P(army[i]);army[i][2]=i==q.viewer?q.slot:i;
            Word(b+0x2f4+4*i)=q.Value(20+i);
            U p=P(data[i]);
            Byte(p)=q.Flag(i+6);Word(p+4)=q.Word(i);
            Word(p+0x24)=q.Value(i);Word(p+0x28)=q.Value(3+i);Word(p+0x2c)=q.Value(6+i);
            Byte(p+0x30)=q.Flag(i+9);
            if (q.Flag(i+12)) Word(p+8)=3;
            if (q.Flag(i+15)) Share(p+0xc,2);
            if (q.Flag(i+18)) Share(p+0x14,0);
            if (q.Flag(i+21)) Share(p+0x1c,1);
        }
        Call(0x7606c0,{0,b},{a});
        Show(Byte(b+0x1a3));Show(Word(b+0x158));Show(Byte(b+0x185));Show(Word(b+0x314));
        Show((Word(a+0x4c)-Word(a+0x48))/16);
        Show((Word(a+0x5c)-Word(a+0x58))/48);
        for(U p=Word(a+0x58);p!=Word(a+0x5c);p+=48) {
            Show(Word(p));Show(Byte(p+0x1c));
            for (U i=0;i<3;++i) Show(Word(p+0x20+4*i));
        }
        Show((Word(a+0x8c)-Word(a+0x88))/4);
        Show(snaps::Size(frame.units));
        for(auto* p=frame.units.begin;p!=frame.units.end;++p) {
            Show(p->id);Show(p->extra);Show(Word(P(p)+0x14));
            Show(p->value.poses[0].object==1);Show(p->value.poses[1].object==2);
        }
        Show(snaps::Size(frame.entities));
        for(auto* p=frame.entities.begin;p!=frame.entities.end;++p) {
            auto& v=p->value;
            Show(p->id);Show(v.mesh!=0);Show(bool(v.model.ptr));Show(Bits(v.f1c[0]));
            Show(Bits(v.f1c[1]));Show(Bits(v.f64));Show(v.flags[1]);
        }
        for (auto& r:refs) Show(r[1]);
    }
};
} // namespace blipframe
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Call(0x106f570);
    return blipframe::Cases<blipframe::Original>(argc,argv);
}
