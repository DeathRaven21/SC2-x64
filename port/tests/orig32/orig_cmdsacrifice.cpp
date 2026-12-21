#include "build_actor.h"
#include "../cmdcapture_fixture.h"

namespace capture {
struct Driver : OriginalBuild {
    U otherArmy[3]{0,0,1},blip[0x780/4]{0x136715c},record[13]{},contact=P(blip);
    U proxy=s+0xac8,blocks[8]{},page[8][4]{};
    static float __thiscall Used(Army*) { return 0; }
    explicit Driver(const Trial& q) : OriginalBuild(q) {
        Check(!vm.Run(callbacks));
        for (U j=0;j<8;++j) blocks[j]=P(page[j]);
        Word(proxy)=P(&proxy);Word(proxy+0x10)=P(blocks);Word(proxy+0x14)=8;
        army.methods[44]=0x80b780;army.methods[42]=0x80b750;
        army.methods[22]=P(reinterpret_cast<void*>(Used));
        Word(P(&army)+0x308)=Bits(q.Cap());Byte(P(&army)+0x30c)=q.Ignore();
        Word(t+0x1b0)=q.Ownerless()?0:q.Allied()?P(&army):P(otherArmy);
        Word(t+0x154)=q.Air()?16:1;
        Word(t+0xb0)=Bits(q.X());Word(t+0xb4)=Bits(-1);Word(t+0xb8)=Bits(16);
        Byte(t+0x745)=q.Capturable();
        if (q.Mobile()) Word(t+0x758)=P(motion);
        Word(t+0x98c)=Bits(q.OtherRate());
        if (q.Busy()) Word(t+0x318)|=1u<<28;
        Word(P(bp[0])+0x50c)=Bits(q.Rate());Word(P(bp[1])+0x510)=Bits(3);
        Word(P(bp[1])+0x51c)=Bits(q.Multiplier());
        Word(P(bp[1])+0x650)=Bits(q.Cost());
        Word(P(bp[1])+0xdc)=q.Width()+(q.Depth()<<8)+0x10000;
        Word(b+0x70c)=Bits(q.Range());
        Call(0x4fb060,{},{contact});blip[0]=0x136715c;
        scripttask32::Attach(vm,contact,"blip");
        Word(contact+0x1a8)=Word(t+0x1b0);Word(contact+0x194)=P(bp[1]);Word(contact+0x1a4)=s;
        Word(contact+0xa8)=Bits(q.X());Word(contact+0xac)=Bits(-1);Word(contact+0xb0)=Bits(16);
        Word(contact+0x14c)=Word(t+0x154);
        Call(0x630860,{contact+0x2cc,0,0,0,n%19==6?0:t});
        Word(contact+0x75c)=P(record);record[1]=q.Visible()?4:16;
        if (q.Linked()) { Word(t+0x990)=P(&contact);Word(t+0x994)=P(&contact)+4; }
        Word(P(command)+0x98)=34;Word(P(command)+0x124)=1;
        Call(0x664000,{P(command)+0x128,q.Missing()?0:q.UseBlip()?contact:t+8});
    }
    ~Driver() {
        Call(0x664000,{P(command)+0x128,0});
        Call(0x630860,{contact+0x2cc});
        Call(0x4fb400,{},{contact});
    }
    bool New(const Trial& q) {
        if (!n) {
            U shell[0x58/4]{},h=P(shell);
            Check(Call(0x6f5d40,{0,0,0,0,h})==h);
            Check(!Word(h+0x3c) && !Word(h+0x40) && !Byte(h+0x48) && !Word(h+0x4c));
            Show(Word(h+0x50));Show(Word(h+0x54));Call(0x6d3e00,{},{h});
        }
        task=Call(0x6f6170,{0,0,0,0,0,P(&parent)},{P(command)+0x124});
        Show(parent.result);Check(bool(task)!=q.Missing());
        if (!task) return false;
        Check(Word(task+0x3c)==P(command) && Word(P(command)+0x34)==task+0x34 && Word(thread+0x10)==task);
        return true;
    }
    void Retarget(U event) {
        Call(0x4087f0,{thread});Word(thread+0x14)=17;
        Call(0x664000,{P(command)+0x128,event?t+8:contact});
        Call(0x6f6a60,{0,task+0x30},{event});Show(0x991+event);
    }
    int Execute(const Trial& q,U tick) {
        Word(t+0xb0)=Word(contact+0xa8)=Bits(q.Leave() && tick>3 ? 30.f:q.X(tick));
        if (n%23==2 && tick==4) Byte(t+0x18d)=1;
        if (n%31==14 && tick==3) Call(0x664000,{task+0x40,0});
        if (n%29==13 && tick==5) Byte(t+0x745)=0;
        if (n%17==7 && tick==5) Word(P(&army)+0x308)=0;
        arm.ready=tick!=2 || n%3==0;
        int result=int(Call(0x6f61f0,{0,task}));
        MoveChild();
        return result;
    }
    void Drop() {
        Call(0x6f5f40,{0,task},{1});task=0;
        Check(Word(P(command)+0x34)==P(command)+0x34);
    }
    void Inspect() {
        if (task) {
            Show(0xa00+Word(task+0x24));Show(Byte(task+0x48));
            Show(Word(task+0x4c));Show(Word(task+0x50));Show(Word(task+0x54));
            U raw=Word(task+0x40);
            Show(!raw?0:raw==t+12?1:2);
        }
        Show(parent.result);Show(Byte(b+0x1a9));Show(Word(proxy+0x1c));
        if (Word(proxy+0x1c)) Check(page[0][0]==b+8);
        Show(Word(t+0x98c));Show(Word(b+0x794)==contact+4);
        ChildState();
    }
};
} // namespace capture
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    Call(0x1097ec0);
    int result=capture::Cases<capture::Driver>(argc,argv);
    scripttask32::Finish();
    return result;
}
