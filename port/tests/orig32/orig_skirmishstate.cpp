#include "frontend_scene.h"
#include "../skirmishstate_fixture.h"

namespace skirmishstate {
using frontend32::Word;
using frontend32::Byte;
constexpr U self=0x18f7000,ex=0x18f6de8,player=0x18f71b8;
static void __stdcall Draw(U p) {
    Check(p==self);
    Display(reinterpret_cast<stats32::Text*>(p+0x9c)->c_str());
}
struct Original {
    frontend32::Scene scene;
    frontend32::Control control;
    U session=0;
    void Start() {
        Check(Call(0xc6d930)==self);
        session=Call(0xad53c0);
        Byte(0x18ca540)=trial.Flag(0);
        Word(0x18f60b4)=trial.Flag(1)?session:0;
        Byte(self+0x70)=trial.Flag(2);
        Byte(self+0x71)=trial.Flag(3);
        Word(self)=trial.Flag(4)?scene.Address():0;
        Byte(self+0x9a)=trial.Flag(5);
        Word(self+0x34)=trial.Row();
        Word(self+0x38)=trial.Flag(6)?control.Address():0;
        Byte(self+0x3c)=trial.Flag(7);
        Byte(self+0xc4)=trial.Flag(8);
        Byte(self+0x50)=trial.Flag(9);
        Call(0x405770,{0,self+0x9c},{P(trial.Map()),U(std::strlen(trial.Map()))});
        Word(self+0xbc)=trial.i;
        Word(player)=trial.Flag(10)?scene.Address():0;
        Byte(player+5)=trial.Flag(11);
        Byte(ex)=trial.Flag(12);
        Byte(ex+0x1d4)=trial.Flag(13);
        Word(ex+12)=trial.Flag(14)?control.Address():0;
        Word(ex+0x1d0)=trial.Count();
        Call(0xc6a160,{U(trial.Offset())});
        Byte(0x18f5b19)=trial.Flag(15);
    }
    ~Original() {
        Word(0x18f60b4)=0;
        Call(0xc6db60);
        Call(bvser32::Slot(session,2),{0,session},{1});
    }
    void Dump() {
        Pending(true,Word(0x18f60b4),Byte(self+0x70),Byte(self+0x71));
        Controls(Call(0xc6d7d0,{self})!=0,Call(0xc6d7e0,{self})&255,int(Call(0xc6d7f0,{self})),
                 Call(0xc6d800,{self})!=0,Call(0xc6d880,{self})&255,Call(0xc6d8a0,{self})&255,
                 Call(0xc6a140,{self})&255);
        Popups(Call(0xc85ca0)!=0,Call(0xc6d900)&255,Call(0xc6d910)&255,Call(0xc6d920)&255,
               Call(0xc6a150)!=0,int(Call(0xc6a170)),int(Call(0xc6a180)));
        State(Word(self+0xbc),Byte(self+0x3c),Byte(ex),Byte(ex+0x1d4));
    }
    void Change() {
        bool ok=Call(0xc7dc50)&255;
        Pending(ok,Word(0x18f60b4),Byte(self+0x70),Byte(self+0x71));
        Byte(self+0x70)=0;
        ok=Call(0xc7dc10,{trial.Flag(1)?0:session})&255;
        Pending(ok,Word(0x18f60b4),Byte(self+0x70),Byte(self+0x71));
        Call(0xc713b0,{0,0,0,0,self});
        Call(0xc6d890,{self});
        Call(0xc6d870,{self});
        Call(0xc6a360);
        if (trial.Flag(16)) Call(0xc6a360);
    }
};
} // namespace skirmishstate
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    frontend32::Prepare();
    stats32::PrepareValues(true);
    HookJump(0xc809d0,reinterpret_cast<void*>(skirmishstate::Draw));
    return skirmishstate::Run<skirmishstate::Original>(argc,argv);
}
