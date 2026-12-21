#include "sti_snapshot.h"
#include "unit_runtime.h"
#include "../unitsample_fixture.h"

namespace unitsample {
using bvser32::Word;
using category32::Category;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Original {
    U sim[0xb30/4]{},actor[6]{},silo[2]{},siloMethods[7]{};
    U attacker[5]{},methods[8]{};
    alignas(8) U guns[3][0x210/4]{},bp[3][0x300/4]{},blip[0x780/4]{};
    unit32::Unit owner,target[4];
    snaps::Snapshot frame{};
    U s=P(sim),a=P(&frame),e=owner.Entity(),u=owner.Obj(),b=P(blip);
    sti32::Variable& entity=*reinterpret_cast<sti32::Variable*>(e+0x70);
    unit32::Variable& unit=*reinterpret_cast<unit32::Variable*>(u+0x2f8);
    static U __thiscall Queued(U p,U i) { return Word(p+4)+i; }
    static U __thiscall Ammo(U p,U i) { return Word(p+4)+i+3; }
    static U __thiscall Capacity(U p,U i) { return Word(p+4)+i+6; }
    static U __thiscall Count(U p) { return Word(p+4); }
    static U __thiscall Weapon(U p,U i) { return Word(p+8+4*i); }
    Category& Cat(U j,U off) { return *reinterpret_cast<Category*>(P(guns[j])+off); }
    Original() {
        entity.Init();unit.Init();
        Word(e+0x1a4)=s;
        Word(s+0xb18)=Word(s+0x9e0)=~0u;
        Word(s+0xae8)=Word(s+0xaec)=s+0xae8;
        Word(b)=0x136715c;
        Word(b+0x60)=Word(b+0x64)=b+0x60;
        Word(b+0x1a4)=s;
        Word(u+0x990)=P(&b);Word(u+0x994)=P(&b+1);
        Call(0x712180,{},{P(actor)});
        Word(u+0x82c)=P(actor);
        attacker[0]=P(methods);
        methods[6]=P(reinterpret_cast<void*>(Count));
        methods[7]=P(reinterpret_cast<void*>(Weapon));
        silo[0]=P(siloMethods);
        siloMethods[4]=P(reinterpret_cast<void*>(Queued));
        siloMethods[5]=P(reinterpret_cast<void*>(Ammo));
        siloMethods[6]=P(reinterpret_cast<void*>(Capacity));
        for (U j=0;j<3;++j) {
            Cat(j,0x110).Init();Cat(j,0x138).Init();
            Call(0x5aa410,{0,0,0,0,P(bp[j])+0x288});
        }
    }
    ~Original() {
        entity.Drop();unit.Destroy();
        for (U off:{0x48,0x58,0x88}) if (Word(a+off)) Call(0x6213c0,{Word(a+off)});
        frame.Destroy();
        Call(0x712270,{},{P(actor)});
        for (U j=0;j<3;++j) {
            Cat(j,0x110).Reset();Cat(j,0x138).Reset();
            Call(0x5a7c20,{P(bp[j])+0x288});
        }
    }
    void TraceCat(const Category& c) {
        Show(c.first);Show(U(c.end-c.begin));
        for (auto* p=c.begin;p!=c.end;++p) Show(*p);
    }
    U published[2]{},index=0;
    void Trace(unit32::Variable& v,U known) {
        U p=P(&v);
        Show(Word(p));
        for (U i=0;i<3;++i) Show(Word(p+0xd4+4*i));
        for (U i=0;i<9;++i) Show(Word(p+0x3c+4*i));
        Show(bool(v.poses[0].object));Show(bool(v.poses[1].object));
        U len=(v.arrays.weapons[1]-v.arrays.weapons[0])/0x130;
        Show(len);
        for (U j=0;j<len;++j) {
            auto& w=v.arrays.W(j);
            TraceCat(w.first);TraceCat(w.second);Show(w.layer);
            for (auto& c:w.layers) TraceCat(c);
            Show(Bits(w.f0));Show(Bits(w.f1));Show(Bits(w.f2));if (known&1u) Show(w.flag);
            known>>=1;
        }
    }
    void Play(Trial q) {
        Word(e+0x190)=q.Word(0);
        for (U j=0;j<3;++j) {
            U w=P(guns[j]),r=P(bp[j]);
            Word(w+0x7c)=q.Layer(j);
            Word(w+0xc0)=q.Word(10+j);Word(w+0xc4)=q.Word(20+j);
            Word(r+0xbc)=q.Radius(j);
            Cat(j,0x110).Add(q.Ordinal(j));
            Cat(j,0x138).Add(q.Ordinal(j)+29);
            U key=q.Key(j);
            auto& c=*reinterpret_cast<Category*>(Call(0x5aa440,{0,0,P(&key),0,0,r+0x288}));
            c.Add(q.Ordinal(j));c.Add(q.Ordinal(j)+136);
        }
        for (U pass=0;pass<2;++pass) {
            for (U i=0;i<4;++i) Word(target[i].Entity()+0x190)=q.Word(70+4*pass+i);
            Word(u+0x774)=q.Flag(3+pass)?target[0].Obj()+4:0;
            Word(u+0x78c)=q.Flag(4+pass)?target[1].Entity()+4:4;
            Word(u+0x79c)=q.Flag(5+pass)?target[2].Obj()+4:0;
            Word(u+0x794)=q.Flag(6+pass)?target[3].Entity()+4:4;
            Byte(u+0x9b2)=q.Refresh(pass);
            Byte(e+0x189)=q.Flag(pass);
            Byte(u+0x18d)=pass && q.Flag(26);
            Byte(u+0x1a9)=pass && q.Flag(27);
            Byte(e+0x1a2)=q.Flag(28+pass);
            silo[1]=q.Word(41+pass);Word(u+0x860)=q.Flag(8+pass)?P(silo):0;
            Word(u+0x848)=q.Flag(30+pass)?P(attacker):0;
            attacker[1]=q.Count(pass);
            for (U j=0;j<3;++j) {
                U w=P(guns[j]);
                attacker[j+2]=q.Slot(pass,j)?w:0;
                Word(w+0x48)=q.Blueprint(pass,j)?P(bp[j]):0;
                Byte(w+0x10c)=q.Flag(j+pass);
            }
            U current=actor[0],prev=actor[2];
            Call(0x79f480,{0,e},{a});
            Show(Byte(u+0x9b2));Show(Byte(b+0x189));Show(Word(b+0x60)!=b+0x60);
            Show(current==unit.poses[1].object);Show(prev==unit.poses[0].object);
            Show(current==actor[2]);Show(current!=actor[0]);
            Trace(unit,q.Known(pass));
            auto count=snaps::Size(frame.units);
            if (count>index) published[index++]=q.Known(pass);
        }
        index=0;
        Show(snaps::Size(frame.units));
        for (auto* p=frame.units.begin;p!=frame.units.end;++p) Trace(p->value,published[index++]);
    }
};
} // namespace unitsample
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    scm32::Prepare();
    Call(0x1098220);
    Call(0x106f570);
    return unitsample::Cases<unitsample::Original>(argc,argv);
}
