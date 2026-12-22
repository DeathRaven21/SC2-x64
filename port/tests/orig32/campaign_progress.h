#pragma once
#include "campaign_display.h"
#include "../campaignprogress_fixture.h"

namespace campaignprogress {
using campaignmenu::Word;
using campaignmenu::Byte;
using campaignmenu::self;
using campaigndisplay::Node;
extern "C" __attribute__((used)) void __cdecl EnableButton(Node* node) {
    Touch(node->Name().c_str(),Byte(P(node)+0x9d));
}
static __attribute__((naked)) void Refresh() {
    asm volatile("pushl %eax;call _EnableButton;addl $4,%esp;ret");
}
extern "C" __attribute__((used)) void __cdecl SetImages(Node* node,const char* name) {
    Style(node->Name().c_str(),name);
}
static __attribute__((naked)) void Configure() {
    asm volatile("pushl %edx;pushl %esi;call _SetImages;addl $8,%esp;ret $12");
}
inline void __thiscall Toggle(Node* node,U value,U notify) {
    Check(value==1 && notify==1);
    Byte(P(node)+0x95)=1;
    Mark(node->Name().c_str());
}
inline void __stdcall SetSelection(U owner,int requested) { Check(owner==self);Select(requested); }
inline void ShowIds(U p,U head) {
    if (p==head) return;
    ShowIds(Word(p),head);
    Id(reinterpret_cast<const stats32::Text*>(p+12)->c_str());
    ShowIds(Word(p+8),head);
}
struct Original : campaignmenu::Original {
    Node nodes[Count];
    Original() {
        HookJump(0xb10000,reinterpret_cast<void*>(Refresh));
        HookJump(0xb1f590,reinterpret_cast<void*>(Refresh));
        HookJump(0xb1f4e0,reinterpret_cast<void*>(Toggle));
        HookJump(0xb102c0,reinterpret_cast<void*>(Configure));
        HookJump(0xc2cbc0,reinterpret_cast<void*>(SetSelection));
        stats32::PrepareValues(true);
        for (int j=0;j<Count;++j) stats32::Init(nodes[j].Name(),controls[j]);
        Word(self)=P(panels[0].scene);Word(self+4)=P(panels[1].scene);
        panels[1].Add(nodes[0].data);panels[1].Add(nodes[1].data);
        Check(!vm.Run(setup));
    }
    void Test(Case t) {
        panels[0].scene[3]=panels[0].scene[2];
        for (int j=2;j<Count;++j) if (t.Has(j)) {
            panels[0].Add(nodes[j].data);
            Byte(P(nodes+j)+0x95)=0;
        }
        Check(!vm.Run(t.Script().c_str()));
        Call(0x405770,{0,self+0x24},{P("PREV"),4});
        Byte(0x18cad49)=t.Unlock();
        Word(0x18ca540)=t.Controller();
        Word(self+0x58)=t.Size();
        Call(0xc2e2c0,{},{self});
        Call(0xc2ec00,{},{self});
        U head=Word(self+0x60);
        ShowIds(Word(head+4),head);
        Call(0x46f8c0,{},{vm.Get(),P("calls")});
        std::printf(" %s",reinterpret_cast<const char*>(Call(0x4a1c90,{vm.Get()})));
        Call(0x426690,{},{vm.Get(),1});
        Check(!vm.Top());
    }
};
} // namespace campaignprogress