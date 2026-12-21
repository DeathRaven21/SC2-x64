#include "command_build.h"
#include "../cmdescort_fixture.h"

namespace escort {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Navigator {
    U* vt;
    U status=0;
    static U __thiscall Status(Navigator* n) { Show(0x62);return n->status; }
    static bool __thiscall Set(Navigator*,const U* p,bool flag) {
        Check(!flag);
        Show(0x63);GoalWords(p);return true;
    }
    static void __thiscall Abort(Navigator*,bool force) { Show(0x80+force); }
    static void __thiscall Speed(Navigator*,bool value) { Show(0x90+value); }
    Navigator() {
        static U methods[19]{};
        methods[4]=P(reinterpret_cast<void*>(Set));
        methods[15]=P(reinterpret_cast<void*>(Status));
        methods[8]=P(reinterpret_cast<void*>(Abort));
        methods[10]=P(reinterpret_cast<void*>(Speed));
        vt=methods;
    }
};
struct Attacker {
    U* vt;
    static void __thiscall Target(Attacker*,const U* t) {
        Check(!t[0] && !t[1] && t[6]==~0u && !(t[7]&255)); Show(0x60);
    }
    static U __thiscall Count(Attacker*) { Show(0x70);return 0; }
    Attacker() {
        static U methods[10]{};
        methods[6]=P(reinterpret_cast<void*>(Count));
        methods[9]=P(reinterpret_cast<void*>(Target));
        vt=methods;
    }
};
struct Original {
    unit32::Unit unit,other;
    U army[0x198/4]{0x137c9bc};
    Navigator nav;
    Attacker attack;
    cmdlist32::Command cmd[2];
    U owner=unit.Obj(),target=other.Obj(),slots[4]{},queue[11]{};
    U sim[0x9d0/4]{},map[0x1578/4]{0,0,0,0,32,32},bp[0x980/4]{},guarded[0x980/4]{};
    unsigned short samples[33*33]{};
    U heights[7]{P(samples),33,33};
    U db[8]{},sets=P(db)+0x18;
    U stage[5]{},thread[7]{};
    command32::Task parent{};
    U task;
    static void Init() {
        cmdbuild32::Register();
        Call(0x1097ec0);Call(0x10671e0);Call(0x10734f0);Call(0x1073780);
    }
    static void Finish() { cmdbuild32::Finish(); }
    explicit Original(const Data& d) {
        sim[0x8d0/4]=P(map);
        Word(owner+0x1b0)=P(army);
        sim[0x9cc/4]=P(db);
        db[6]=db[7]=sets;
        map[0]=P(heights);
        for (U u:{owner,target}) {
            U p=u+0x7f0;
            Word(p)=Word(p+4)=p;Word(p+8)=Word(p+12)=Word(p+20)=p+24;Word(p+16)=p+40;
            Word(u+0x1ac)=P(sim);
            Word(u+0xa0)=Bits(1);
        }
        Word(owner+0x19c)=P(bp);
        Word(target+0x19c)=P(guarded);
        guarded[0x5c/4]=1;
        bp[0xdc/4]=0x10203;
        guarded[0xdc/4]=0x10405;
        guarded[0x78c/4]=Bits(d.w);guarded[0x790/4]=Bits(d.h);
        Byte(P(bp)+0x229)=d.unpack;
        bp[0x254/4]=Bits(d.range);bp[0x258/4]=Bits(d.speed);
        Word(owner+0xb0)=Bits(d.x);Word(owner+0xb4)=Bits(2);Word(owner+0xb8)=Bits(d.z);
        Word(target+0xb0)=Bits(12);Word(target+0xb4)=Bits(3);Word(target+0xb8)=Bits(20);
        Byte(target+0x18c)=d.building;
        Word(target+0x318)=d.upgrading?64:0;
        Word(target+0x758)=d.otherMoving?target:0;
        Word(owner+0x758)=d.ownMoving?owner:0;
        Word(owner+0x858)=d.navigator?P(&nav):0;
        Word(owner+0x848)=d.attacker?P(&attack):0;
        Word(owner+0x318)=d.immobile?2:0;
        Word(owner+0x738)=0x08000000;
        Word(owner+0x75c)=P(queue);
        Word(owner+0x35c)=5;
        Byte(owner+0x9af)=d.tracking;
        Byte(P(bp)+0x2d6)=!d.tracking;
        map[0x1534/4]=1;
        map[2]=map[3]=3;map[4]=10;map[5]=18;
        nav.status=d.status;
        queue[4]=P(slots);queue[5]=P(slots)+8*d.count;
        for (U i=0;i<2;++i) {
            U c=cmd[i].Addr();
            Word(c+0x34)=Word(c+0x38)=c+0x34;
            Word(c+0x98)=41;
            Word(c+0xa4)=Bits(12.f+.0005f*float(d.mode));Word(c+0xac)=Bits(20);
            slots[2*i]=c+4;
        }
        Set(d.point);
        Call(0x408d00,{P(stage)});
        Call(0x4084e0,{0,0,0,0,0,P(stage)},{P(thread)});
        Call(0x6d3ca0,{0,0,0,0,0,P(thread)},{P(&parent),owner,P(sim),0});
        task=Call(0x6d3f30,{},{P(&parent),owner,cmd[0].Addr()});
        Check(task==thread[4] && Word(task+0x28)==P(&parent.result));
        Check(Word(task+0x3c)==P(&parent) && Word(task)==0x1369a20);
    }
    void Set(bool point) {
        U t[8]{point?2u:1u,point?0u:target+12,0,Bits(13.25f),Bits(1),Bits(10.5f),~0u,0};
        Call(0x6926e0,{cmd[0].Addr()+0x124,0,0,0,P(t)});
    }
    void Retarget(bool point) {
        Set(point);
        Call(0x6dc490,{0,task+0x30},{2});
    }
    void State() {
        Show(parent.result);
        Show(Word(owner+0x318));Show(Word(owner+0x31c));
        Show(Word(cmd[0].Addr()+0x34)!=cmd[0].Addr()+0x34);Show(Word(owner+0x7dc)==target+4);
        Show((Word(target+0x7fc)-Word(target+0x7f8))/4);Show(Byte(owner+0x9b2));
        Vec(reinterpret_cast<void*>(owner+0x7e4));
    }
    void Snapshot(float margin) {
        Show(Word(task+0x24));Show(Word(task+0x50));
        for (U i=0;i<2;++i) Show(Byte(task+0x70+i));
        Show(Word(task+0x74)==target+4);Show(Word(task+0x48)==cmd[0].Addr()+4);
        Vec(reinterpret_cast<void*>(task+0x7c));Vec(reinterpret_cast<void*>(task+0x88));
        U goal[3]{};
        Call(0x6db720,{task},{P(goal)});
        Vec(goal);Vec(reinterpret_cast<void*>(task+0x88));
        Show(Call(0x6db830,{0,0,0,0,0,task},{Bits(margin)})&255);
        Show(Call(0x6db9f0,{0,task})&255);
        Show(Call(0x6dbb70,{},{task,target})&255);
        Show(Call(0x6db930,{task},{7,3,19,14,0,0,0,0,0})&255);
        State();
    }
    void Move() {
        Call(0x6dbd40,{},{task});
        GoalWords(reinterpret_cast<void*>(task+0x94));
    }
    void Step(U n) {
        if (n%8==0) Byte(target+0x18d)=1;
        if (n%8==2) Byte(target+0x1a9)=1;
        if (n%8==4) Word(target+0x318)|=1u<<14;
        if (n%11==1) Call(0x799d70,{0,0,0,0},{owner});
        if (n%5==0) Word(task+0x24)=2;
        if (n%29==0) Word(task+0x24)=6;
        Show(Call(0x6dc0b0,{0,task}));
        Show(Word(task+0x24));Show(Word(task+0x74)==owner+4);Show(Word(task+0x74)==target+4);
        Vec(reinterpret_cast<void*>(task+0x7c));State();
        Byte(target+0x18d)=0;
        Byte(target+0x1a9)=0;
    }
    void Begin() { Call(0x6dc080,{0,task});State(); }
    void Destroy() {
        Call(0x6db050,{0,task},{1});
        Check(thread[4]==P(&parent));
        State();
        parent.Drop();
        Call(0x408570,{},{P(thread)});
    }
};
} // namespace escort
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return escort::Cases<escort::Original>(argc,argv);
}