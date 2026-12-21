#include "weapon_script.h"
#include "unit_runtime.h"
#include "height_map.h"
#include "../attackrange_fixture.h"

namespace attackrange {
using bvser32::Word;
using floats::Bits;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Notice {
    U vt,prev,next;
    static void __thiscall Event(Notice*,U event) { Print(event); }
    void Add(U head) {
        static U method=P(reinterpret_cast<void*>(Event));vt=P(&method);
        prev=next=head;Word(head)=Word(head+4)=P(&prev);
    }
};
struct Original : weaponvm::Script {
    terrain32::Map heights{16,16};
    U map[0x1578/4]{P(&heights)},sim[0xb70/4]{},body[0x900/4]{};
    unit32::Unit owner,victim,parent;
    unit32::Entity plain;
    weaponunit32::Weapon guns[2];
    U slots[2]{guns[0].Obj(),guns[1].Obj()},u=owner.Obj(),army[3]{0,0,1};
    U bp[2][0x3c0/4]{},blip[0x780/4]{0x136715c},b=P(blip),motion[0xf0/4]{},records[26]{};
    U attacker[0xb0/4]{0x1367f84},a=P(attacker),other[0xb0/4]{0x1367f84},t=P(other)+0x68;
    U queue[11]{},cmd[0x150/4]{},links[6]{},probe[13]{};
    Notice observer;
    Original() : Script(setup) {
        U vt=Word(u+8);Call(0x4fb060,{},{u+8});Word(u+8)=vt;
        scripttask32::Attach(state,u+8,"weapon");
        Word(P(sim)+0x8d0)=P(map);Word(u+0x1ac)=P(sim);
        Word(u+0x848)=a;Word(u+0x1b0)=P(army);Word(a+0x40)=u;
        Word(u+0xb0)=Word(u+0xb8)=Bits(2);Word(b+0x75c)=P(records);
        Word(u+0x75c)=P(queue);Word(parent.Obj()+0x848)=P(other);
        observer.Add(a+4);
        Word(a+0x90)=P(slots);Word(a+0x94)=P(slots+2);
        probe[10]=slots[0];probe[12]=u;
        for (U n=0;n<2;++n) {
            U gun=slots[n],data=P(bp[n]);
            Call(0x5aa410,{0,0,0,0,data+0x288});
            Word(data+0x84)=6;Word(data+0xc8)=Bits(180);
            Word(gun+0x44)=P(sim);Word(gun+0x48)=data;Word(gun+0x50)=a;
            Word(gun+0x54)=u;Word(gun+0x98)=~0u;Word(gun+0xd0)=Bits(1);
        }
    }
    void Run(const Sample& s) {
        float point[3]{s.x,s.y,s.z};
        for (U e:{plain.Obj(),b,victim.Entity()}) {
            std::memcpy(reinterpret_cast<void*>(e+0xa8),point,12);
            std::memcpy(reinterpret_cast<void*>(e+0xc4),point,12);
            Word(e+0x14c)=1;Word(e+0x194)=P(body);Word(e+0x1a4)=P(sim);
        }
        Word(victim.Obj()+0x758)=s.Bit(13)?P(motion):0;
        Call(0x630860,{b+0x2cc,0,0,0,s.kind==3?victim.Obj():0});
        records[14]=s.mask;Byte(u+0x18c)=s.Building();
        U objects[]{plain.Obj(),victim.Entity(),b,b,0};
        U e=objects[s.kind];
        Word(t)=e?1:2;std::memcpy(reinterpret_cast<void*>(t+12),point,12);
        Call(0x664000,{t+4,e});
        Call(0x664000,{u+0x1f4,s.Bit(14)?parent.Entity():0});
        for (U n=0;n<2;++n) {
            U gun=slots[n],data=P(bp[n]);
            Byte(data+0x123)=s.Bit(17);Word(data+0x11c)=Bits(s.Track(n));
            Byte(data+0x130)=s.Bit(18+n);Byte(data+0x12c)=s.Bit(20+n);
            Byte(gun+0x10c)=s.Bit(22+n);Word(gun+0x7c)=s.Bit(24+n)?127:0;
            Byte(gun+0x10f)=s.Bit(26+n);
            Word(gun+0xc4)=Bits(s.Max(n));Word(gun+0xc8)=Bits(s.Min(n)*s.Min(n));
            Word(gun+0xcc)=Bits(s.Max(n)*s.Max(n));Word(data+0xd0)=Bits(s.Hover(n));
            Call(0x664000,{gun+0x60,s.Bit(28+n)?e:0});
        }
        Print(float(CallF(0x693c70,{0,a})));
        Note(Call(0x693d90,{0,a},{e?e:plain.Obj()})&255);
        Note(Call(0x693e70,{0,a},{t})&255);
        Note(Call(0x693f50,{0,a},{t})&255);Note(Call(0x694050,{0,a},{P(point)})&255);
        Note(Call(0x694190,{0,a},{t})&255);
        Note(Call(0x694000,{0,a},{0,t})&255);Note(Call(0x6940f0,{0,a},{0,P(point)})&255);
        for (auto gun:slots) {
            Note(Call(0x694000,{0,a},{gun,t})&255);
            Note(Call(0x6940f0,{0,a},{gun,P(point)})&255);
            Note(Call(0x694250,{0,a},{gun,t})&255);
            Print(Call(0x7df1d0,{0,0,0,0,0,gun},{t}));
            Note(Call(0x694cc0,{0,0,0,0,0,a},{gun})==Call(0x6a1400,{0,0,0,0,t}));
        }
        if (Call(0x693bc0,{0,a},{t})) Note(Call(0x694160,{0,a},{t})&255);
        queue[4]=P(links);queue[5]=P(links)+8*s.count;
        links[0]=s.Bit(10)?P(cmd)+4:0;links[2]=s.Bit(11)?P(cmd)+4:0;
        Word(P(cmd)+0x98)=s.order;Word(P(cmd)+0x124)=Word(t);
        Call(0x664000,{P(cmd)+0x128,e});
        Byte(plain.Obj()+0x185)=s.Bit(7);Byte(plain.Obj()+0x1a1)=s.Bit(8);
        Note(Call(0x696fe0,{P(probe)})&255);
        Byte(u+0x9b2)=0;Call(0x696240,{0,a},{e});
        Note(Byte(u+0x9b2));Note(Word(u+0x78c)==(e?e+4:0));
        Events();
    }
    ~Original() {
        Call(0x630860,{b+0x2cc,0,0,0,0});
        for (U link:{u+0x78c,u+0x1f4,t+4,P(cmd)+0x128,slots[0]+0x60,slots[1]+0x60})
            Call(0x664000,{link,0});
        for (auto& data:bp) Call(0x5a7c20,{P(data)+0x288});
        Call(0x4fb400,{},{u+8});
    }
};
} // namespace attackrange
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    int rc=attackrange::Cases<attackrange::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}