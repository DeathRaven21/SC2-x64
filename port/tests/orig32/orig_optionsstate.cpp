#include "frontend_scene.h"
#include "../optionsstate_fixture.h"

namespace optionsstate {
using frontend32::Word;
using frontend32::Byte;
constexpr U self=0x18f6d10;
static void __stdcall Update(U p) { Check(p==self);Display(); }
static void __stdcall Apply(U p,U a,U b) { Check(p==self);Saved(a,b); }
static void __fastcall Main(U p,U,U show) { Check(p==0x18f6ae8);mainmenu::Service("main",show); }
static void Prepare() {
    frontend32::Prepare();
    frontend32::focus=[](U p) { Focused(p!=0); };
    HookJump(0xc615b0,reinterpret_cast<void*>(Update));
    HookJump(0xc61bf0,reinterpret_cast<void*>(Apply));
    HookJump(0xc638c0,reinterpret_cast<void*>(Bindings));
    HookJump(0xc59130,reinterpret_cast<void*>(Main));
    Word(0x18ca63c)=0;
    Word(0x18ca66c)=Word(0x18ca770)=0;
}
struct Original {
    frontend32::Scene panels[SceneCount];
    frontend32::Control items[Count];
    U records[3][0xd0/4]{};
    void Start() {
        std::memset(reinterpret_cast<void*>(self),0,0x70);
        for (U j=0;j<SceneCount;++j) panels[j].Reset(trial.Flag(j),trial.Flag(j+6));
        for (U j=0;j<Count;++j) {
            items[j].Init(names[j]);
            if (trial.Flag(12+j)) panels[trial.Page()].Add(items[j]);
        }
        Byte(0x18ca540)=trial.Flag(19);
        Byte(0x18cf225)=trial.Flag(20);
        Byte(0x18f3d14)=trial.Flag(25);
        Byte(0x18f60b0)=trial.Flag(26);
        Byte(0x18f6aec)=trial.Flag(27);
        Byte(0x18f253c)=Byte(0x18f253d)=0;
        Byte(self+0x6c)=1;
        Byte(self+0x48)=trial.Flag(21);
        Word(self)=panels[Home].Address();
        Word(self+8)=panels[AV].Address();
        Word(self+12)=panels[Controls].Address();
        Word(self+16)=panels[Interface].Address();
        Word(self+20)=trial.Flag(22)?panels[Advanced].Address():0;
        Word(self+24)=panels[Layout].Address();
        Word(self+0x68)=trial.Lines();
    }
    void Fields() {
        U row[3]{1,2,3},choice[16]{};
        Call(0xc5e130,{P(row)});
        Check(!row[0] && !row[1] && !row[2]);
        std::memset(choice,0xff,sizeof choice);
        Call(0xc5e140,{},{P(choice)});
        Check(!choice[5] && choice[6]==15 && !choice[12] && choice[13]==15 &&
              !choice[14] && !Byte(P(choice)+0x3c));
        Call(0xc5e0f0,{trial.Flag(23)?items[Group].Address():0});
        Call(0xc5e0d0,{self,trial.Flag(24)?items[List].Address():0});
        Call(0xc5e110,{U(trial.Offset())});
        Metadata(Call(0xc5e090)&255,Call(0xc5e0a0),Call(0xc5e0b0),Call(0xc5e0e0,{self}),
                 Call(0xc5e0c0,{self}),int(Call(0xc5e120)),int(Call(0xc64a40)));
    }
    void Page() { Call(0xc63530+(trial.Page()-1)*16); }
    void Read() {
        Word(self+0x20)=P(records);
        Word(self+0x24)=Word(self+0x28)=P(records+3);
        for (U j=0;j<3;++j) {
            U p=P(records[j]);
            U bar=items[j==1?Other:Bar].Address();
            Word(p+0x5c)=bar;
            Word(p+0x4c)=U(-100);
            Word(p+0x50)=trial.Minimum(j);
            Word(p+0x54)=trial.Maximum(j);
            Word(bar+0xa4)=trial.Fraction();
        }
        stats32::Text name{};
        stats32::Init(name,trial.Key());
        Call(0xc62e70,{P(&name),0,0,0,self});
        stats32::Take(name);
        for (auto& v:records) Sample(int(v[0x4c/4]));
    }
    void BindingsPage() { Check(Call(0xc66120)==1); }
    void Close(bool save) { Call(save?0xc625a0:0xc625c0); }
    void Dump() {
        U visible=0;
        int page=-1;
        for (U j=0;j<SceneCount;++j) {
            if (panels[j].Visible()) visible|=1u<<j;
            if (Word(self+4)==panels[j].Address()) page=int(j);
        }
        State(Byte(self+0x48),page,Call(0xc5e100,{self})==items[Selection].Address(),
              Call(0xc638b0)&255,visible,Byte(0x18f253c),Byte(0x18f253d));
    }
};
} // namespace optionsstate
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    optionsstate::Prepare();
    return optionsstate::Run<optionsstate::Original>(argc,argv);
}
