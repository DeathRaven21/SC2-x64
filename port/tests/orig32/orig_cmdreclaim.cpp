#include "build_actor.h"
#include "../cmdreclaim_fixture.h"

namespace reclaim {
struct Recon {
    U* vt;
    U methods[5]{};
    bool visible=false;
    static U __thiscall Visibility(Recon* r,U p,U flags) {
        Check(flags==8);Show(Word(p));return r->visible?flags:0;
    }
    Recon():vt(methods) { methods[4]=P(reinterpret_cast<void*>(Visibility)); }
};
struct World : OriginalBuild {
    Recon recon;
    U blip[0x780/4]{},wreck[0x2f0/4]{},w=P(wreck),l=P(blip),v=guards[0].Obj();
    U proxy=s+0xac8,blocks[8]{},page[8][4]{};
    explicit World(const Trial& q):OriginalBuild(q) {
        Check(!vm.Run(reclaim::script) && !vm.Run(q.Replacement()));
        Call(0x4fb060,{},{w});unit32::SetupEntity(w);Word(w)=0x137bf74;
        Call(0x4fb060,{},{l});blip[0]=0x136715c;
        Call(0x4fb060,{},{v+8});unit32::SetupEntity(v+8,true);
        scripttask32::Attach(vm,w,"wreck");scripttask32::Attach(vm,l,"blip");
        scripttask32::Attach(vm,v+8,"salvage");
        for (U j=0;j<8;++j) blocks[j]=P(page[j]);
        Word(proxy)=P(&proxy);Word(proxy+0x10)=P(blocks);Word(proxy+0x14)=8;
        Word(s+0x8dc)=P(vm.wrapper);
        recon.visible=bool(n&1);army.methods[8]=0x80b6d0;Word(P(&army)+0x270)=P(&recon);
        if (q.Close()) { Byte(P(bp[0])+0x2d6)=1;Word(b+0x768)=0; }
        Word(P(bp[0])+0x528)=Bits(q.Range());Word(P(bp[0])+0x53c)=Bits(q.Rate());
        Word(P(bp[0])+0x260)=Bits(14);
        Word(P(bp[1])+0xdc)=q.Width()+(q.Depth()<<8)+0x10000;
        if (q.Patrol()) Word(b+0x318)|=1u<<12;
        if (q.Guard()) Word(b+0x318)|=1u<<4;
        if (q.Assist()) Word(b+0x318)|=1u<<30;
        Byte(b+0x18d)=Byte(t+0x18d)=0;
        Word(t+0x94)=Bits(q.HP());Byte(t+0x1a9)=q.Destroyed();
        Byte(t+0x744)=q.Allow();Byte(b+0x744)=1;
        Word(t+0x720)=Bits(q.Regen());
        if (q.NoReclaim()) Word(t+0x31c)|=1u<<7;
        Word(w+0x2d4)=Bits(q.ReclaimTime());Word(w+0x2d0)=Bits(q.Energy());Word(w+0x2cc)=Bits(q.Mass());
        Word(v+0x2e4)=Bits(q.ReclaimTime());Word(v+0x2e8)=Bits(q.Mass());Word(v+0x2ec)=Bits(q.Energy());
        Byte(v+0x744)=1;
        for (U e:{t+8,w,v+8,l}) {
            Word(e+0x194)=P(bp[1]);Word(e+0x1a4)=s;
            Word(e+0x14c)=q.Air()?16:1;
            Word(e+0x98)=Bits(1);Word(e+0xa8)=Bits(q.X());Word(e+0xac)=Bits(2);Word(e+0xb0)=Bits(16);
            if (e!=t+8) {
                Word(e+0x8c)=Bits(float(5+n%17));Word(e+0x90)=Bits(20);
                Word(e+0xd4)=Bits(n%3==0?.75f:1.f);
            }
        }
        Call(0x630860,{l+0x2cc,0,0,0,q.LostSource()?0:t});
        Word(P(command)+0x124)=1;Word(P(command)+0x13c)=~0u;
        U dst=q.Self()?b+8:q.Contact()?l:q.UseProp()?w:t+8;
        Call(0x664000,{P(command)+0x128,q.Absent()?0:dst});
    }
    ~World() {
        Call(0x664000,{P(command)+0x128,0});
        Call(0x630860,{l+0x2cc});
        for (U e:{w,l,v+8}) Call(0x4fb400,{},{e});
    }
    bool New(const Trial& q) {
        if (!n) {
            U shell[0x70/4]{},h=P(shell);
            Call(0x6f19e0,{0,0,0,0,h});
            Check(Word(h)==0x136a028 && !Word(h+0x3c) && !Word(h+0x40) && !Byte(h+0x48) &&
                  !Byte(h+0x58) && !Word(h+0x5c));
            Call(0x6d3e00,{},{h});
        }
        task=Call(0x6f1e50,{},{P(&parent),P(command)+0x124});
        Show(parent.result);Check(bool(task)!=q.Absent());
        if (!task) return false;
        Check(Word(task+0x3c)==P(command) && Word(P(command)+0x34)==task+0x34 && Word(thread+0x10)==task);
        Check(army.econ[31]==Word(task+0x5c));
        for (U j=0;j<3;++j) Show(Word(task+0x4c+4*j));
        return true;
    }
    void Retarget(const Trial& q) {
        Call(0x4087f0,{thread});Word(thread+0x14)=23;
        U tgt=P(command)+0x124;
        Word(tgt)=q.PositionOnly()?2:1;
        Word(tgt+12)=Bits(22);Word(tgt+16)=Bits(2);Word(tgt+20)=Bits(16);
        Call(0x664000,{tgt+4,q.PositionOnly()?0:w});
        Call(0x6f30a0,{0,task+0x30},{n%3});Show(0x990+n%3);
    }
    int Execute(const Trial& q,U tick) {
        arm.ready=q.Ready(tick);
        if (U p=Word(task+0x40)) Word(p+0xa4)=Bits(q.X(tick));
        if (tick==4 && n%31==7) Call(0x664000,{task+0x40,0});
        U request=Word(task+0x5c);
        Word(request+8)=Bits(1);Word(request+20)=Bits(q.Available(tick));
        int result=int(Call(0x6f1ef0,{0,task}));
        MoveChild();
        return result;
    }
    void Drop() {
        Call(0x6f1c20,{0,task},{1});task=0;
        Check(Word(P(command)+0x34)==P(command)+0x34 && army.econ[31]==P(army.econ)+0x7c);
    }
    void State() {
        if (task) {
            Show(0xa00+Word(task+0x24));Show(Byte(task+0x58));Show(Byte(task+0x48));
            U e=Word(task+0x40);
            Show(!e?0:e==t+12?1:e==w+4?2:e==l+4?3:e==v+12?4:5);
            for (U j=0;j<4;++j) Show(Word(task+0x60+4*j));
        }
        Show(parent.result);Show(Byte(thread+0x18));Show(Word(thread+0x14));
        Show(Byte(w+0x2e4));Show(Word(w+0xd4));Show(Word(v+0xdc));Show(Word(v+0x94));
        Show(Word(proxy+0x1c));
        Show(Word(b+0x78c)==w+4);Show(Word(b+0x78c)==v+12);
        for (U i=0;i<3;++i) { Show(army.econ[2+i]);Show(army.econ[20+i]); }
        OriginalBuild::State();
    }
};
} // namespace reclaim

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    unit32::RegisterUnits(false,false);
    for (auto f:{0x107d6f0,0xb661b0,0x1097ec0}) Call(f);
    int result=reclaim::Run<reclaim::World>(argc,argv);
    scripttask32::Finish();
    return result;
}
