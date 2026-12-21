#include "command_build.h"
#include "../cmdmove_fixture.h"

namespace cmdmove {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U owner,other,parentAddress;
static void __cdecl Destination(U u,float* p,U* r,bool army,bool reserve) {
    Check(u==owner && !reserve);
    for (int i=0;i<4;++i) Check(!r[i]);
    Adjust(p,army);
}
extern "C" __attribute__((used)) void __cdecl TakeTransport(U parent,U unit) {
    Check(unit==other && parent==parentAddress);Show(0xab);
}
static __attribute__((naked)) void Transport() {
    asm volatile("pushl %esi\n\tpushl %edi\n\tcall _TakeTransport\n\taddl $8,%esp\n\tret");
}
struct Rules {
    U* vt;
    U methods[51]{},category[8]{},bits=0;
    static U __thiscall Lookup(Rules* r,const char* name) {
        Check(!std::strcmp(name,"TRANSPORTATION"));Show(0xaa);
        return P(r->category);
    }
    explicit Rules(bool match) : vt(methods) {
        methods[50]=P(reinterpret_cast<void*>(Lookup));
        category[2]=1;
        category[4]=P(&bits);category[5]=P(&bits)+4;
        bits=match?32:0;
    }
};
struct Navigator {
    U* vt;
    U prev=P(&prev),next=P(&prev);
    bool success;
    float goal[2];
    bool Linked() const { return next!=P(&prev); }
    static void __thiscall Abort(Navigator*,bool force) { Show(0x80+force); }
    static void __thiscall Speed(Navigator*,bool value) { Show(0x90+value); }
    static void __thiscall Moving(Navigator* self,bool value) { Show(0x300+value+2*self->Linked()); }
    static bool __thiscall Begin(Navigator* self,const float* p,bool flag) {
        Check(!flag);Show(0x100+self->Linked());Point(p[0],p[1]);return self->success;
    }
    static float* __thiscall Goal(Navigator* self,float* p) {
        Show(0x200);std::memcpy(p,self->goal,8);return p;
    }
    static bool __thiscall Set(Navigator* self,const int* area,bool flag) {
        Check(!flag);Show(0x400);Show(area[0]);Show(area[1]);
        self->goal[0]=float(area[0]);self->goal[1]=float(area[1]);return self->success;
    }
    static bool __thiscall Update(Navigator* self,const float* p) {
        Show(0x500);Point(p[0],p[2]);
        self->goal[0]=p[0];self->goal[1]=p[2];return self->success;
    }
    explicit Navigator(const Data& d) : success(d.success),goal{d.goal[0],d.goal[1]} {
        static U methods[18]{};
        methods[2]=P(reinterpret_cast<void*>(Begin));
        methods[4]=P(reinterpret_cast<void*>(Set));
        methods[5]=P(reinterpret_cast<void*>(Update));
        methods[8]=P(reinterpret_cast<void*>(Abort));
        methods[10]=P(reinterpret_cast<void*>(Speed));
        methods[13]=P(reinterpret_cast<void*>(Goal));
        methods[17]=P(reinterpret_cast<void*>(Moving));
        vt=methods;
    }
};
struct Attacker {
    U* vt;
    static void __thiscall Target(Attacker*,const U* t) {
        Check(!t[0] && !t[1] && t[6]==~0u && !(t[7]&255));
        Show(0x60);
    }
    Attacker() {
        static U table[10]{};
        table[9]=P(reinterpret_cast<void*>(Target));
        vt=table;
    }
};
struct Original {
    unit32::Unit unit,target;
    Rules rules;
    Navigator nav;
    Attacker attack;
    cmdlist32::Command cmd[3];
    U slots[4]{},queue[11]{},agent[0x70/4]{},army[0x198/4]{0x137c9bc};
    U sim[0x92c/4]{},map[0x1578/4]{0,0,0,0,32,32},bp[0x300/4]{};
    unsigned short samples[33*33]{};
    U heights[7]{P(samples),33,33};
    std::vector<U> db=std::vector<U>(0x50174/4);
    U grid=P(db.data())+0x50160;
    U stage[5]{},thread[7]{};
    command32::Task parent{};
    U task=0;
    bool form;
    static void Init() {
        cmdbuild32::Register();
        U entry[3]{},head[2]{P(entry+1),P(entry+1)};
        entry[1]=entry[2]=P(head);
        Call(0x6eba70,{P(entry)});
        Check(entry[0]==0x1369d94 && entry[1]==P(entry+1) && entry[2]==entry[1]);
        Check(head[0]==P(head) && head[1]==P(head));
        U first[8]{},second[8]{},victim[2]{};
        for (U p:{P(first),P(second)}) Call(0x664000,{p+4,P(victim)});
        Check(victim[1]==P(second+1) && second[2]==P(first+1));
        Call(0x659980,{0,P(first)});
        Check(victim[1]==P(second+1) && !second[2]);
        Call(0x659980,{0,P(second)});
        Check(!victim[1]);
        HookJump(0x701f40,reinterpret_cast<void*>(Destination));
        HookJump(0x6ca5e0,reinterpret_cast<void*>(Transport));
        for (U i=0;i<46;++i) Show(Call(0x6ea910,{i})&255);
    }
    static void Finish() { cmdbuild32::Finish(); }
    explicit Original(const Data& d) : rules(d.transportation),nav(d),form(d.form) {
        owner=unit.Obj();other=target.Obj();parentAddress=P(&parent);
        Call(0xb5a790,{grid,32},{32});
        sim[0x928/4]=P(db.data());
        sim[0x8d0/4]=P(map);
        sim[0x8cc/4]=P(&rules);
        map[0]=P(heights);
        Word(owner+0x1ac)=Word(other+0x1ac)=P(sim);
        Word(owner+0x1b0)=P(army);
        Byte(P(army)+0x194)=d.army;
        Word(owner+0x19c)=Word(other+0x19c)=P(bp);
        bp[0x5c/4]=37;
        bp[0xdc/4]=0x10203;
        Byte(P(bp)+0x229)=d.unpack;
        Word(owner+0xb0)=Bits(9);Word(owner+0xb4)=Bits(2);Word(owner+0xb8)=Bits(10);
        Word(owner+0x768)=d.agent?P(agent):0;
        Word(owner+0x858)=d.nav?P(&nav):0;
        Word(owner+0x848)=d.attacker?P(&attack):0;
        Word(owner+0x318)=d.immobile?2:0;
        Word(other+0x864)=1;
        if (d.related) { Word(owner+0x784)=other+4;Word(other+4)=owner+0x784; }
        Check(Call(0x6ba700,{owner})==(d.related?other:0));
        if (d.equal) agent[0x68/4]=0xd000c;
        Word(owner+0x75c)=d.count?P(queue):0;
        Word(cmd[0].Addr()+0x98)=d.first;
        Word(cmd[1].Addr()+0x98)=d.second;
        queue[4]=P(slots);queue[5]=P(slots)+8*d.count;queue[7]=d.queueType;
        for (U i=0;i<3;++i) {
            U c=cmd[i].Addr();
            Word(c+0x34)=Word(c+0x38)=c+0x34;
            Word(c+0x124)=2;
            Word(c+0x130)=Bits(12.5f);
            Word(c+0x138)=Bits(13.5f);
            if (i<d.count) slots[2*i]=c+4;
        }
        Call(0x408d00,{P(stage)});
        Call(0x4084e0,{0,0,0,0,0,P(stage)},{P(thread)});
        Call(0x6d3ca0,{0,0,0,0,0,P(thread)},{parentAddress,owner,P(sim),0});
        U c=d.explicitCommand?cmd[2].Addr():0;
        float point[]{d.point[0],d.point[2]};
        int area[9]{8,8,12,14};
        switch (d.kind) {
        case 0: task=Call(0x6eb010,{0,0,0,0,0,P(d.point)},{parentAddress,U(d.transport)});break;
        case 1: task=Call(0x6eb090,{},{parentAddress,P(point),c,U(d.fixed)});break;
        case 2: task=Call(0x6eb0f0,{0,0,0,0,P(area),parentAddress},{c,U(d.fixed)});break;
        case 3: task=Call(0x6eb120,{0,0,0,0,0,P(d.point)},{parentAddress,Bits(d.radius)});break;
        case 4: task=Call(0x6eb8e0,{0,P(d.point),0,0,0,parentAddress});break;
        case 5: task=Call(0x6eb960,{0,0,0,0,0,parentAddress},{P(point)});break;
        case 6: task=Call(0x6eb9c0,{0,parentAddress,P(area)});break;
        }
        Check(task==thread[4] && Word(task+0x10)==parentAddress && Word(task+0x28)==P(&parent.result));
        Check(Word(task)==(form?0x1369e00u:0x1369d9cu));
        if (!form) {
            Check(Word(task+0x54)==parentAddress);
            Byte(task+0x6a)=d.reserve;
            Byte(task+0x6d)=d.adjust;
            if (d.reserve) {
                int r[]{5,5,7,7};
                Call(0x79eec0,{P(r),0,0,0,owner},{1});
            }
        }
    }
    bool HasListener(int i) const {
        auto h=cmd[i].Addr()+0x34;
        return Word(h)!=h;
    }
    void State() {
        Show(parent.result);Show(thread[6]&255);Show(thread[5]);
        Show(Word(owner+0x318));Show(Call(0x6ba700,{owner})!=0);
        Show(nav.Linked());Show(HasListener(0));Show(HasListener(2));
        for (int k=0;k<4;++k) Show(Word(owner+0x8b4+4*k));
    }
    void Snapshot() {
        Show(Word(task+0x24));
        U g=task+(form?0x54:0x58);
        Show(Word(g));Show(Word(g+4));
        if (form) Show(Byte(task+0x5c));
        else {
            for (U i=0;i<6;++i) Show(Byte(task+0x68+i));
            Show(Word(task+0x70));
        }
        State();
    }
    void Step() { Show(Call(form?0x6eb540:0x6ea960,{0,task}));Snapshot(); }
    void CommandEvent(U id) {
        for (int i=0;i<3;++i) if (HasListener(i)) {
            Check(Word(cmd[i].Addr()+0x34)==task+0x4c);
            Call(form?0x6eb5f0:0x6eabc0,{0,task+0x48},{id});
        }
        Call(form?0x6eb680:0x6eabb0,{0,task+0x3c},{0});
        Snapshot();
    }
    void NavEvent(U id) {
        thread[5]=7;
        Call(0x4087f0,{P(thread)});
        if (nav.Linked()) {
            Check(nav.next==task+0x34);
            Call(form?0x6eb570:0x6eab10,{0,task+0x30},{id});
        }
        Snapshot();
    }
    void Destroy() {
        Call(form?0x6eb690:0x6eadb0,{0,task},{1});
        Check(thread[4]==parentAddress);
        State();
        parent.Drop();
        Call(0x408570,{},{P(thread)});
        Call(0xb5a800,{0,grid});
    }
};
} // namespace cmdmove
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdmove::Cases<cmdmove::Original>(argc,argv);
}
