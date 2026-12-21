#include "command_build.h"
#include "unit_weapon.h"
#include "../cmdattack_fixture.h"

namespace attack {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Rules {
    U* vt;
    U methods[51]{},masks[2][10]{};
    static U __thiscall Lookup(Rules* r,const char* name) {
        return P(r->masks[!std::strcmp(name,"DIRECTFIRE")]);
    }
    explicit Rules(bool yes) : vt(methods) {
        methods[50]=P(reinterpret_cast<void*>(Lookup));
        for (U i=0;i<2;++i) {
            auto p=masks[i];
            p[4]=P(p+8);p[5]=P(p+9);p[6]=P(p+10);p[7]=p[4];p[8]=i*yes;
        }
    }
};
struct Navigator {
    U* vt;
    U goal[3]{},status=0;
    static bool __thiscall Set(Navigator* n,const U* p,bool flag) {
        Check(!flag);Show(0x63);Vec(p);std::memcpy(n->goal,p,12);return true;
    }
    static void __thiscall Track(Navigator*,U e) { Check(e);Show(0x64); }
    static U __thiscall Get(Navigator* n,U out) {
        Show(0x65);std::memcpy(reinterpret_cast<void*>(out),n->goal,12);return out;
    }
    static U __thiscall Status(Navigator* n) { Show(0x62);return n->status; }
    static void __thiscall Abort(Navigator*,bool force) { Show(0x80+force); }
    static void __thiscall Moving(Navigator*,bool v) { Show(0x90+v); }
    Navigator() {
        static U methods[19]{};
        methods[3]=P(reinterpret_cast<void*>(Set));
        methods[6]=P(reinterpret_cast<void*>(Track));
        methods[8]=P(reinterpret_cast<void*>(Abort));
        methods[12]=P(reinterpret_cast<void*>(Get));
        methods[15]=P(reinterpret_cast<void*>(Status));
        methods[17]=P(reinterpret_cast<void*>(Moving));
        vt=methods;
    }
};
struct Attacker {
    U data[0xb0/4]{},methods[43]{},wp[0x3c0/4]{};
    weaponunit32::Weapon w;
    U gun=w.Obj(),a=P(data);
    const Data& d;
    static void __thiscall Assign(Attacker* self,U* t) {
        Show(0x70+t[0]);Call(0x6926e0,{self->a+0x68,0,0,0,P(t)});
    }
    static void __thiscall Reset(Attacker*) { Show(0x75); }
    static void __thiscall Halt(Attacker*) { Show(0x76); }
    static bool __thiscall Range(Attacker* self,U g,U) {
        Show(0xa0+!!g);return g && self->d.inRange;
    }
    static bool __thiscall Hover(Attacker* self,U) { Show(0xa2);return self->d.inHover; }
    static bool __thiscall Close(Attacker* self,U) { Show(0xa3);return self->d.close; }
    static bool __thiscall Clear(Attacker* self,U,U) { Show(0xa4);return self->d.clear; }
    static bool __thiscall Guard(Attacker* self,U) { Show(0xa5);return self->d.late; }
    explicit Attacker(const Data& entry,U owner,U sim,bool peer) : d(entry) {
        std::memcpy(methods,reinterpret_cast<void*>(0x1367f84),sizeof methods);
        methods[9]=P(reinterpret_cast<void*>(Assign));
        methods[11]=P(reinterpret_cast<void*>(Halt));
        methods[22]=P(reinterpret_cast<void*>(Range));
        methods[24]=P(reinterpret_cast<void*>(Hover));
        methods[25]=P(reinterpret_cast<void*>(Close));
        methods[26]=P(reinterpret_cast<void*>(Clear));
        methods[29]=P(reinterpret_cast<void*>(Reset));
        methods[31]=P(reinterpret_cast<void*>(Guard));
        data[0]=P(methods);data[1]=data[2]=a+4;data[0x40/4]=owner;
        data[0x90/4]=P(&gun);data[0x94/4]=P(&gun)+4;
        Byte(a+0xad)=d.peer;
        Call(0x5aa410,{0,0,0,0,P(wp)+0x288});
        wp[0x84/4]=6;wp[0xdc/4]=Bits(peer?d.peerRange:d.weapon);
        Word(gun+0x44)=sim;Word(gun+0x48)=P(wp);Word(gun+0x50)=a;Word(gun+0x54)=owner;
        Word(gun+0xcc)=Bits(d.weapon*d.weapon);Word(gun+0x7c)=127;
        Byte(gun+0x10c)=peer || d.gun;
    }
};
struct Original {
    unit32::Unit unit,other,ally;
    Rules rules;
    Navigator nav;
    cmdlist32::Command cmd,link;
    U owner=unit.Obj(),target=other.Obj(),peer=ally.Obj(),c=cmd.Addr();
    U slots[2]{c+4},queue[11]{},linked[2]{link.Addr()+4};
    U sim[0xb70/4]{},map[0x1578/4]{0,0,0,0,32,32},bp[0x980/4]{},victim[0x980/4]{};
    unsigned short samples[33*33]{};
    U heights[7]{P(samples),33,33},db[8]{};
    U agent[0x120/4]{},guarded[0x120/4]{},group[0xc0/4]{},ref=P(group);
    U stage[5]{},thread[7]{};
    command32::Task parent{};
    U task;
    Attacker a,b;
    static void Init() {
        cmdbuild32::Register();
        for (U f:{0x1097ec0,0x10671e0,0x1070a20,0x1070a40,0x10734f0,0x1073780}) Call(f);
    }
    static void Finish() { cmdbuild32::Finish(); }
    explicit Original(const Data& d) : rules(d.direct),a(d,owner,P(sim),false),b(d,peer,P(sim),true) {
        if (!d.i) {
            U storage[0x84/4]{},blank=P(storage);
            Check(Call(0x6bc3d0,{},{blank})==blank);
            Check(Word(blank+0x54)==1 && Word(blank+0x6c)==~0u && Byte(blank+0x82));
            Check(!Byte(blank+0x81) && !Byte(blank+0x80) && !Word(blank+0x58));
            Vec(reinterpret_cast<void*>(blank+0x74));
            Word(blank+0x1c)=owner;
            Call(0x6bdfe0,{},{blank});
        }
        sim[0x8d0/4]=P(map);sim[0x8cc/4]=P(&rules);sim[0x9cc/4]=P(db);
        db[6]=db[7]=P(db)+0x18;map[0]=P(heights);
        for (U u:{owner,target,peer}) {
            Word(u+0x1ac)=P(sim);Word(u+0xa0)=Bits(1);
            Word(u+0x19c)=u==target?P(victim):P(bp);
        }
        victim[0x5c/4]=1;
        bp[0xdc/4]=0x10203;
        Byte(P(bp)+0x229)=d.unpack;bp[0x25c/4]=Bits(9);bp[0x250/4]=Bits(10);
        Byte(P(bp)+0x2d6)=d.canFly;Byte(P(bp)+0x2da)=d.hover;bp[0x310/4]=Bits(d.engage);
        Word(owner+0xb0)=Bits(d.x);Word(owner+0xb4)=Bits(2);Word(owner+0xb8)=Bits(d.z);
        Word(target+0xb0)=Bits(12);Word(target+0xb4)=Bits(3);Word(target+0xb8)=Bits(20);
        Word(target+0x154)=1;Word(owner+0x154)=d.airborne?16:1;
        Word(owner+0x758)=d.motion?owner:0;
        Word(owner+0x858)=d.nav?P(&nav):0;
        Word(owner+0x848)=d.attacker?a.a:0;Word(peer+0x848)=b.a;
        Word(owner+0x318)=d.unlock?2:0;Word(owner+0x740)=d.hold?2:0;
        Word(owner+0x75c)=P(queue);Byte(owner+0x9af)=d.bypass;
        Word(owner+0x768)=P(agent);
        agent[0x70/4]=Bits(d.brake*d.brake);agent[0x40/4]=d.group==1 || d.inRange;
        agent[0x44/4]=d.group?P(&ref):0;
        group[0x58/4]=Bits(d.limit);group[0x3c/4]=0x100010;group[0x4c/4]=d.group==3;
        nav.status=d.status;
        queue[4]=P(slots);queue[5]=P(slots)+8;
        Word(c+0x34)=Word(c+0x38)=c+0x34;
        Word(c+0x98)=d.order;Word(c+0x100)=c+0x110;Word(c+0x104)=c+0x114+4*d.peer;
        Word(c+0x110)=owner+8;Word(c+0x114)=peer+8;
        if (d.linked) {
            Word(c+0x154)=P(linked);Word(c+0x158)=P(linked)+8;
            Byte(link.Addr()+0x14c)=d.late;
        }
        switch (d.refuse) {
        case 1: Word(target+0x31c)=1u<<16;break;
        case 2: Word(target+0x90)=2;break;
        case 3: Word(owner+0x7e4)=Word(owner+0x7e8)=Word(owner+0x7ec)=Bits(1);break;
        case 4: Word(owner+0x7dc)=target+4;break;
        case 5: case 6: case 7:
            Word(owner+0x31c)=1;
            Word(owner+0x7a4)=Bits(18);Word(owner+0x7a8)=Bits(1);Word(owner+0x7ac)=Bits(19);
            Word(owner+0x79c)=target+4;
            guarded[0x28/4]=d.refuse==5?1:2;Word(target+0x768)=P(guarded);
            Word(target+0x94)=Bits(1);Word(target+0x98)=Bits(d.refuse==6?2:1);break;
        }
        Set(d.point,d.mobile);
        Call(0x408d00,{P(stage)});
        Call(0x4084e0,{0,0,0,0,0,P(stage)},{P(thread)});
        Call(0x6d3ca0,{0,0,0,0,0,P(thread)},{P(&parent),owner,P(sim),0});
        task=d.formed?Call(0x6bc340,{},{P(&parent),c+0x124}):Call(0x6bc2b0,{},{P(&parent),c+0x124,0});
        Check(task==thread[4] && Word(task+0x28)==P(&parent.result));
        Check(Word(task+0x48)==P(&parent) && Word(task)==0x1368ddc);
    }
    void Set(bool point,bool mobile) {
        U t[8]{point?2u:1u,point?0u:target+12,0,Bits(13.25f),Bits(1),Bits(10.5f),~0u,U(mobile)};
        Call(0x6926e0,{c+0x124,0,0,0,P(t)});
    }
    void State() {
        Show(0xee);
        Show(parent.result);Show(Word(task+0x24));Show(Word(task+0x4c)==c);Show(Byte(c+0x14c));
        Show(Word(task+0x40)!=task+0x40);Show(Word(task+0x34)!=task+0x34);
        Show(!!(Word(owner+0x318)&8));Show(thread[5]);Show(Byte(P(thread)+0x18));
        Show(Byte(task+0x80));Show(Byte(task+0x81));Show(Byte(task+0x82));
        Show(Word(task+0x54));Show(Word(task+0x58)==target+12);Show(Word(a.a+0x68));
        Vec(reinterpret_cast<void*>(task+0x74));
    }
    void Run(const Data&) {
        for (int i=0;i<3;++i) {
            U result=Call(0x6bcd40,{0,task});Show(result);
            if (result!=0) break;
        }
    }
    void Measure(const Data& d) {
        if (!Word(task+0x4c)) Call(0x6bc5b0,{0,task});
        Show(CallSSE(0x6bc750,{0,0,0,0,0,task}));
        Show(Call(0x6bc920,{0,0,0,0,0,task},{Bits(d.limit)})&255);
        Show(Call(0x6bc8c0,{0,0,0,0,0,task})&255);
        Byte(task+0x82)=d.first;
        Show(Call(0x6bc9c0,{0,task})&255);
        Call(0x6bcc60,{0,0,0,0,0,task});
        Show(Call(0x6bccc0,{0,0,0,0,0,task},{task+0x54})&255);
        Show(Call(0x6bccc0,{0,0,0,0,0,task},{task+0x54})&255);
        if (d.i%17==0) {
            Byte(target+0x18d)=1;
            Show(Call(0x6bc8c0,{0,0,0,0,0,task})&255);
            Show(Call(0x6bc920,{0,0,0,0,0,task},{Bits(d.limit)})&255);
        }
        if (d.i%13==0) {
            Byte(P(a.wp)+0x12e)=1;
            Show(Call(0x7a1e80,{0,0,0,0,0,owner})&255);
        }
    }
    void Events(const Data& d) {
        Word(task+0x24)=(d.i/10)%7;
        thread[5]=19;Call(0x4087f0,{P(thread)});
        Call(0x6bdd60,{0,task+0x30},{d.event});
    }
    void Retarget(const Data& d) {
        Byte(target+0x18d)=0;
        Set(d.late,!d.mobile);thread[5]=27;
        Call(0x7f4820,{c});
        if (d.i%11==0) Call(0x6bdd60,{0,task+0x30},{4});
    }
    void Destroy() {
        Call(0x6bc4b0,{0,task},{1});
        Check(thread[4]==P(&parent));
        Show(!!(Word(owner+0x318)&8));Show(Word(a.a+0x68));
        parent.Drop();
        Call(0x408570,{},{P(thread)});
    }
};
} // namespace attack
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return attack::Cases<attack::Original>(argc,argv);
}
