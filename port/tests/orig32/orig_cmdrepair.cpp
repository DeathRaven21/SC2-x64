#include "build_actor.h"
#include "../cmdrepair_fixture.h"

namespace cmdrepair {
struct Driver : OriginalBuild {
    explicit Driver(const Sample& q):OriginalBuild(q) {
        Word(b+0x708)=Bits(Range(n));
        Word(b+0x318)|=Assistance(n);
        Byte(P(bp[0])+0x555)=(n&2) && n%7==4;
        Word(t+0xb0)=Bits(X(n));Word(t+0xb4)=Bits(-1);Word(t+0xb8)=Bits(18);
        Byte(t+0x746)=n%19!=6;
        Word(t+0x324)=Bits(float(n%3)*.5f);
        Word(t+0x318)|=StateFlags(n);
        if (n%5==1) Word(t+0x31c)|=1u<<22;
        bp[1][0x740/4]=Bits(n%5?0:12);
        Byte(P(bp[1])+0x2d6)=n&1;
        bp[1][0x78c/4]=Bits(2);bp[1][0x790/4]=Bits(3);
        if (n%15==4) Word(t+0x154)=16;
        if (n%3==0) Word(t+0x768)=P(other);
        other[0x28/4]=n%7-1;
        if (n&1) Call(0x630860,{t+0x78c,0,0,0,b+8});
        Word(b+0x94)=Bits(7);Word(b+0x98)=Bits(10);
    }
    ~Driver() {
        Call(0x630860,{t+0x78c});Call(0x630860,{P(command)+0x128});
    }
    void New() {
        task=Call(0x6c4a00,{},{P(&parent),t});
        Check(Word(task)==0x13691b0 && Word(task+0x58)==t+4 && Word(task+0x54)==P(command));
        Check(Word(task+0x3c)==b && Word(task+0x28)==P(&parent.result));
        Check(Word(thread+0x10)==task && Word(P(command)+0x34)==task+0x34);
    }
    void Retarget(U flag) {
        Call(0x4087f0,{thread});Word(thread+0x14)=4;
        Call(0x630860,{P(command)+0x128,0,0,0,flag==0?0:(flag==1?b+8:t+8)});
        Call(0x6c4920,{0,task+0x30},{flag});
        Show(0x900+flag);
    }
    int Execute(U tick) {
        arm.ready=tick!=2 || n%4!=0;
        Byte(b+0x363)=tick==2 && n%4==1;
        Byte(b+0x365)=tick==3 && n%5==2;
        if (tick==4 && n%8==3) Word(b+0x7bc)=P(guardsList+1);
        int result=int(Call(0x6c3d50,{0,task}));
        MoveChild();
        return result;
    }
    void Drop() {
        Call(0x6c39f0,{0,task},{1});task=0;
        Check(Word(P(command)+0x34)==P(command)+0x34);
    }
    void Inspect() {
        if (task) {
            Show(Word(task+0x24));Show(Call(0x6c3c20,{0,0,0,0,task})&255);Show(Word(task+0x58)==t+4);
            Show(Word(task+0x60)==t+4);Show(Word(task+0x68)==b+4);
            Show(Word(task+0x70));Show(Byte(task+0x74));Show(Byte(task+0x75));
            Show(Word(task+0x4c));Show(Byte(task+0x50));
        }
        Show(parent.result);
        ChildState();
    }
};
} // namespace cmdrepair
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    int result=cmdrepair::Cases<cmdrepair::Driver>(argc,argv);
    scripttask32::Finish();
    return result;
}
