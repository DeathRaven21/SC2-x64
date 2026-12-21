#include "command_build.h"
#include "../cmdpatrol_fixture.h"

namespace patrol {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Rules {
    U* vt;
    U methods[51]{},category[8]{};
    static U __thiscall Lookup(Rules* r,const char* name) {
        Check(!std::strcmp(name,"PATROLHELPER"));Show(0xaa);
        return P(r->category);
    }
    Rules() : vt(methods) {
        methods[50]=P(reinterpret_cast<void*>(Lookup));
    }
};
struct Navigator {
    U* vt;
    U prev=P(&prev),next=P(&prev);
    bool success;
    bool Linked() const { return next!=P(&prev); }
    static void __thiscall Abort(Navigator*,bool force) { Show(0x80+force); }
    static void __thiscall Speed(Navigator*,bool value) { Show(0x90+value); }
    static void __thiscall Moving(Navigator* n,bool value) { Show(0x300+value+2*n->Linked()); }
    static bool __thiscall IsMoving(Navigator*) { Show(0x500);return false; }
    static bool __thiscall Set(Navigator* n,const int* area,bool flag) {
        Check(!flag);Show(0x400);Goal(area);return n->success;
    }
    explicit Navigator(bool ok) : success(ok) {
        static U methods[19]{};
        methods[4]=P(reinterpret_cast<void*>(Set));
        methods[8]=P(reinterpret_cast<void*>(Abort));
        methods[10]=P(reinterpret_cast<void*>(Speed));
        methods[17]=P(reinterpret_cast<void*>(Moving));
        methods[18]=P(reinterpret_cast<void*>(IsMoving));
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
    unit32::Unit unit;
    Rules rules;
    Navigator nav;
    Attacker attack;
    cmdlist32::Command cmd[2];
    U owner=unit.Obj(),slots[4]{},queue[11]{},agent[0x70/4]{};
    U sim[0x9d0/4]{},map[0x1578/4]{0,0,0,0,32,32},bp[0x300/4]{};
    unsigned short samples[33*33]{};
    U heights[7]{P(samples),33,33};
    U db[8]{},sets=P(db)+0x18;
    U stage[5]{},thread[7]{};
    command32::Task parent{};
    U task;
    static void Init() {
        cmdbuild32::Register();
        Call(0x10734f0);Call(0x1073780);
    }
    static void Finish() { cmdbuild32::Finish(); }
    explicit Original(const Data& d) : nav(d.success) {
        sim[0x8d0/4]=P(map);
        sim[0x8cc/4]=P(&rules);
        sim[0x9cc/4]=P(db);
        db[6]=db[7]=sets;
        map[0]=P(heights);
        Word(owner+0x1ac)=P(sim);
        Word(owner+0x19c)=P(bp);
        bp[0x5c/4]=37;
        bp[0xdc/4]=0x10203;
        bp[0xec/4]=0x10501;
        Byte(P(bp)+0x229)=d.unpack;
        bp[0x260/4]=Bits(d.scan);
        Byte(owner+0x18f)=d.alt;
        Word(owner+0xb0)=Bits(d.x);Word(owner+0xb4)=Bits(2);Word(owner+0xb8)=Bits(d.z);
        Word(owner+0x768)=d.agent?P(agent):0;
        agent[10]=d.agentMode;
        Word(owner+0x858)=d.navigator?P(&nav):0;
        Word(owner+0x848)=d.attacker?P(&attack):0;
        Word(owner+0x318)=(d.immobile?2:0)|(d.terminate?1u<<26:0);
        Word(owner+0x8a0)=Bits(d.margin);
        Word(owner+0x7a4)=Bits(70);
        Word(owner+0x75c)=P(queue);
        queue[4]=P(slots);queue[5]=P(slots)+8*d.count;queue[8]=d.prior;
        for (U i=0;i<2;++i) {
            U c=cmd[i].Addr();
            Word(c+0x34)=Word(c+0x38)=c+0x34;
            Word(c+0x98)=i?d.last:d.current;
            Word(c+0x124)=2;
            Word(c+0x130)=Bits(i?20.125f:9.5f);
            Word(c+0x138)=Bits(i?4.5f:10.f);
            slots[2*i]=c+4;
        }
        Call(0x408d00,{P(stage)});
        Call(0x4084e0,{0,0,0,0,0,P(stage)},{P(thread)});
        Call(0x6d3ca0,{0,0,0,0,0,P(thread)},{P(&parent),owner,P(sim),0});
        int area[9]{8,8,12,14,9,10,10,12,2};
        task=d.form ? Call(0x6ee580,{},{P(&parent),P(area)})
                    : Call(0x6ee510,{},{P(&parent),P(area),U(d.aggressive)});
    }
    void CheckStart() {
        Check(task==thread[4] && Word(task+0x10)==P(&parent) && Word(task+0x28)==P(&parent.result));
        Check(Word(task+0x48)==P(&parent) && !Word(task+0x4c) && Word(task)==0x1369e94);
        Snapshot();
    }
    void State() {
        Show(parent.result);Show(thread[6]&255);Show(thread[5]);
        Show(Word(owner+0x318));Show(Word(owner+0x7a4));
        Show(nav.Linked());Show(Word(cmd[0].Addr()+0x34)!=cmd[0].Addr()+0x34);
        Show(db[6]!=sets);
    }
    void Snapshot() {
        Show(Word(task+0x24));Show(Word(task+0xb8));Show(Word(task+0x74));
        Show(Byte(task+0x78));Show(Byte(task+0x79));Show(Byte(task+0x7a));
        Goal(reinterpret_cast<void*>(task+0x50));
        Show(Call(0x6ed340,{},{task})&255);
        if (Word(task+0x4c)) {
            Check(Word(task+0x4c)==cmd[0].Addr());
            for (U k=0;k<15;++k) Show(Word(task+0x7c+4*k));
        }
        State();
    }
    void Step() { Show(Call(0x6ee2c0,{0,task}));Snapshot(); }
    void NewCommand() {
        Word(cmd[0].Addr()+0x130)=Bits(17.25f);
        Call(0x6ee480,{0,task+0x30},{2});Snapshot();
    }
    void Event(U id) {
        thread[5]=7;
        Call(0x4087f0,{P(thread)});
        Call(0x6ee420,{0,task+0x3c},{id});
        Snapshot();
    }
    void UnknownState() { Word(task+0x24)=4;Step(); }
    void Destroy() {
        Call(0x6ecdb0,{0,task},{1});
        Check(thread[4]==P(&parent));
        State();
        parent.Drop();
        Call(0x408570,{},{P(thread)});
    }
};
} // namespace patrol
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return patrol::Cases<patrol::Original>(argc,argv);
}
