#include "custom_ai_menu.h"
#include "campaign_menu.h"
#include "../customaipreset_fixture.h"

namespace customaipreset {
extern "C" __attribute__((used)) void __cdecl CustomAIEdit(customaimenu::Label* label,U text) {
    label->text=Read(text);
}
static __attribute__((naked)) void Edit() {
    asm volatile("pushl %eax;pushl %ecx;call _CustomAIEdit;addl $8,%esp;ret");
}
struct Original {
    script32::State vm;
    Original() {
        campaignmenu::wrapper=P(vm.wrapper);
        HookJump(0xac1100,reinterpret_cast<void*>(campaignmenu::State));
        HookJump(0xb15bd0,reinterpret_cast<void*>(Edit));
        Check(!vm.Run(setup));
    }
    void Test(Case t) {
        customaimenu::Menu menu;
        Option range{0},choice{1},number{2},str{3};
        U bar[0xec/4]{},controls[4][11]{};
        customaimenu::Label labels[4];
        for (auto* option:{&range,&choice,&number,&str}) {
            const U p=option->Address(),kind=option->kind;
            Field(p+4)=t.Enabled(kind);Field(p+8)=kind;
            Field(p+Option::name[kind]+60)=P(controls[kind]);
            labels[kind].text="initial";
            controls[kind][kind==1?9:6]=P(labels+kind);
        }
        bar[0x84/4]=1;
        bar[0xa4/4]=floats::Bits(.4f);
        controls[0][7]=P(bar);
        U level=t.Difficulty();
        U a=range.Address()+0x44,b=choice.Address()+0x44;
        Field(a)=floats::Bits(t.Low());Field(a+4)=floats::Bits(t.High());Field(a+8)=floats::Bits(.25f);
        if (t.Have()) Call(0xc31ea0,{a},{level,floats::Bits(t.Range())});
        for (U j=0;j<9;++j) StringCall(0xc32020,b,Item(j));
        Call(0xc32320,{b},{level,U(t.Index())});
        Field(Call(0xc3b870,{number.Address()+0x88,0,0,0,0,P(&level)}))=floats::Bits(t.Numeric());
        Set(Call(0xc3ba70,{0,P(&level),0,0,0,str.Address()+0xa0}),t.String());
        menu.Category({number.Address(),range.Address()});
        menu.Category({choice.Address(),str.Address()});
        Call(0xc342e0,{},{level});
        Check(!vm.Top() && !vm.Run(("assert(calls=="+std::to_string(t.i+1)+")").c_str()));
        Dump(int(Field(customaimenu::self+0x24)),floats::FromBits(Field(a+8)),floats::FromBits(bar[0xa4/4]),
             Read(choice.Address()+0x64),floats::FromBits(Field(number.Address()+0x44)),Read(str.Address()+0x44),
             labels[0].text,labels[1].text,labels[2].text,labels[3].text);
    }
};
} // namespace customaipreset

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    customaimenu::Setup();
    return customaipreset::Run<customaipreset::Original>(argc,argv);
}