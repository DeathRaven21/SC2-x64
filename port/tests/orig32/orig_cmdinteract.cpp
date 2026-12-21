#include "command_build.h"
#include "../cmdinteract_fixture.h"

namespace cmdinteract {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U owner,other,self,catalog,currentTask,reply;
static void __cdecl Destination(U u,float* p,U* r,bool flag,bool reserve) {
    Check(u==owner && reserve);
    for (int i=0;i<4;++i) Check(!r[i]);
    Change(p[0],p[1],p[2],flag);
}
extern "C" __attribute__((used)) void __cdecl MoveGoal(U parent,const int* words,U cmd,U flag) {
    Check(parent==currentTask && !cmd && !flag);
    Goal(words);
}
static __attribute__((naked)) void Move() {
    asm volatile("pushl 8(%esp)\n\tpushl 8(%esp)\n\tpushl %esi\n\tpushl %edi\n\t"
                 "call _MoveGoal\n\taddl $16,%esp\n\tret");
}
static void __thiscall Kill(void* target,U source,const char* method,float amount) {
    Check(!source || source==owner+8);
    Event(0x500+(P(target)==other+8)*2+bool(source),method,amount);
}
static void __thiscall Raise(void* target,U source,const char* method,float amount) {
    Check(P(target)==other+8 && source==owner+8);
    Event(0x505,method,amount);
}
static void Verify(U vendor,U users,U code) {
    auto first=Word(users+8),last=Word(users+12);
    Check(last-first==4 && Word(first)==owner+8);
    Show(code+(vendor==self));
}
extern "C" __attribute__((used)) bool __cdecl OpenVendor(U vendor,U users) {
    Verify(vendor,users,0x710);
    return reply&1;
}
static __attribute__((naked)) void Open() {
    asm volatile("pushl %edi\n\tpushl %esi\n\tcall _OpenVendor\n\taddl $8,%esp\n\tret");
}
static bool __stdcall Costumes(U vendor,U users,U items) {
    Verify(vendor,users,0x720);
    Check(items==catalog+0x98);
    return reply&2;
}
static bool __stdcall Weapons(U vendor,U users,U items) {
    Verify(vendor,users,0x730);
    Check(items==catalog+0xa8);
    return reply&4;
}
struct Navigator {
    U* vt;
    static void __thiscall Abort(Navigator*,bool stop) { Show(0x810+stop); }
    Navigator() {
        static U table[9]{};
        table[8]=P(reinterpret_cast<void*>(Abort));
        vt=table;
    }
};
struct Original {
    unit32::Unit unit,target;
    Navigator nav;
    command32::Task parent{};
    U motion[0x94/4]{},agent[0x70/4]{},army[0x198/4]{0x137c9bc};
    U bp[0x8b0/4]{},bp2[0x8b0/4]{},items[0xb8/4]{},ours[2]{},store[2]{};
    U sim[0x92c/4]{},map[0x1578/4]{0,0,8,8,24,24};
    unsigned char cells[32*32]{};
    unsigned short samples[33*33]{};
    U heights[7]{P(samples),33,33};
    std::vector<U> db=std::vector<U>(0x50174/4);
    U grid=P(db.data())+0x50160;
    bool vend=false;
    static void Init() {
        cmdbuild32::Register();
        HookJump(0x701f40,reinterpret_cast<void*>(Destination));
        HookJump(0x6eb0f0,reinterpret_cast<void*>(Move));
        HookJump(0x79aa90,reinterpret_cast<void*>(Kill));
        HookJump(0x79b380,reinterpret_cast<void*>(Raise));
        HookJump(0x7da840,reinterpret_cast<void*>(Open));
        HookJump(0x7da920,reinterpret_cast<void*>(Costumes));
        HookJump(0x7daf40,reinterpret_cast<void*>(Weapons));
    }
    static void Finish() { cmdbuild32::Finish(); }
    explicit Original(const Data& d) {
        owner=unit.Obj();other=target.Obj();self=P(ours);catalog=P(items);
        reply=d.reply;
        for (int i=0;i<3;++i) Call(0xb5a790,{grid-20*(2-i),32},{32});
        db[0]=P(sim);
        sim[0x928/4]=P(db.data());
        sim[0x8d0/4]=P(map);
        map[0]=P(heights);
        map[0x1428/4]=P(cells);
        map[0x142c/4]=map[0x1430/4]=32;
        Word(owner+0x1ac)=Word(other+0x1ac)=P(sim);
        Word(owner+0x1b0)=P(army);
        Byte(P(army)+0x194)=d.army;
        Word(owner+0x19c)=P(bp);
        bp[0xdc/4]=d.fp;bp[0xec/4]=(d.fp&0xff0000)|0x302;
        Byte(owner+0x18f)=d.alternate;
        Word(owner+0xb0)=Bits(16);Word(owner+0xb4)=Bits(2);Word(owner+0xb8)=Bits(16);
        std::memcpy(reinterpret_cast<void*>(owner+0xa0),d.rotation,16);
        motion[0]=owner;
        Word(owner+0x758)=P(motion);
        Word(owner+0x768)=P(agent);
        Word(owner+0x858)=d.nav?P(&nav):0;
        Word(owner+0x844)=self;
        ours[0]=owner;ours[1]=catalog;
        Word(other+0x19c)=P(bp2);
        bp2[0xdc/4]=0x10203;
        Word(other+0xb0)=Bits(d.x);Word(other+0xb4)=Bits(-1);Word(other+0xb8)=Bits(d.z);
        Byte(other+0x18d)=d.dead;
        Word(other+0x31c)=d.eligible?(1u<<19):0;
        std::memcpy(bp2+0x784/4,d.physics,16);
        bp2[0x89c/4]=d.range;
        Byte(P(bp2)+0x8a0)=d.autoVend;
        Byte(P(bp2)+0x8a1)=d.kill;
        store[0]=other;store[1]=catalog;
        Word(other+0x844)=P(store);
        parent.unit=owner;parent.sim=P(sim);
    }
    ~Original() {
        for (int i=0;i<3;++i) Call(0xb5a800,{0,grid-20*(2-i)});
    }
    void Direct() {
        Check(!Call(0x6d6ac0,{P(&parent)}));
        U users[10]{P(users),P(users),P(users+6),P(users+6),P(users+10),P(users+6)};
        Check(!(Call(0x7da7f0,{0,0,0,0,P(store),P(users)})&255));
        users[3]+=4;users[6]=owner+8;
        Show(Call(0x7da780,{P(store),0,0,0,0,P(users)})&255);
    }
    void Reserve(int low,int high) {
        int r[]{low,low,high,high};
        Call(0x79eec0,{P(r),0,0,0,owner},{1});
    }
    void Create(bool vendor,int mode) {
        vend=vendor;
        U t=mode==0?0:mode==1?owner:other;
        currentTask=Call(vend?0x6d7cc0:0x6d73f0,{0,0,0,0,0,P(&parent)},{t});
        Check(Word(currentTask)==(vend?0x1369950u:0x1369904u));
        Check(Word(currentTask+0x28)==P(&parent.result) && !parent.result);
        if (t) Check(Word(t+4)==currentTask+0x34);
        Reserve(4,6);
    }
    void Grid() {
        for (int i=0;i<4;++i) Show(Word(owner+0x8b4+i*4));
        Show(Byte(owner+0x9b3));
        U hash=0;
        for (int i=0;i<32;++i) hash=hash*37+Word(Word(grid)+i*4);
        Show(hash);
    }
    void Step(int state) {
        Word(currentTask+0x24)=state;
        Show(Call(vend?0x6d7760:0x6d6f30,{0,currentTask}));Show(Word(currentTask+0x24));
        Show(agent[0x38/4]);Show(agent[0x58/4]);Show(agent[0x5c/4]);
        Grid();
    }
    void Destroy(int state) {
        Reserve(10,16);
        Word(currentTask+0x24)=state;
        Call(vend?0x6d7530:0x6d6d00,{0,currentTask},{1});
        Check(!Word(owner+4) && !Word(other+4));
        Show(parent.result);Grid();
    }
};
} // namespace cmdinteract
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdinteract::Cases<cmdinteract::Original>(argc,argv);
}
