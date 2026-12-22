#pragma once
#include "campaign_menu.h"
#include "../campaigndisplay_fixture.h"

namespace campaigndisplay {
using campaignmenu::Word;
using campaignmenu::self;
using campaignmenu::Byte;
using stats32::Text;
struct Node {
    U data[0x120/4]{};
    Text& Name() { return *reinterpret_cast<Text*>(data+22); }
    Text& Path(int i) { return *reinterpret_cast<Text*>(data+40+i*7); }
    explicit Node() {
        for (int i=0;i<4;++i) Path(i).capacity=15;
    }
    ~Node() {
        stats32::Take(Name());
        for (int i=0;i<4;++i) stats32::Take(Path(i));
    }
};
inline Node* marker;
inline script32::State* game;
inline U prefs[1],prefvt[17];
inline int current;
inline std::string label,text;
inline U __cdecl Preferences() { return P(prefs); }
inline U __fastcall Read(U owner,U,U out,Text* key) {
    Check(owner==P(prefs));
    Profile(key->c_str());
    std::memset(reinterpret_cast<void*>(out),0,20);
    Call(0x46f8c0,{},{game->Get(),P(key->c_str())});
    Call(0x46f450,{0,out},{P(game->wrapper),U(-1)});
    Call(0x426690,{},{game->Get(),1});
    return out;
}
inline int __fastcall Integer(U owner,U,Text* key,int fallback) {
    Check(owner==P(prefs));
    Current(key->c_str(),fallback);
    return current;
}
inline void __stdcall LabelText(Node* node,const Text* value,U a,U b) {
    Check(!a && !b);
    label=node->Name().c_str();text=value->c_str();
}
extern "C" __attribute__((used)) U __cdecl FormatTooltip(const char* table,const char* key,Text* out) {
    stats32::Init(*out,Lookup(table,key).c_str());
    return P(out);
}
static __attribute__((naked)) void Tooltip() {
    asm volatile("pushl 4(%esp);pushl %edi;pushl %ecx;call _FormatTooltip;addl $12,%esp;ret $4");
}
extern "C" __attribute__((used)) void __cdecl Medal(Node* node,const char* path) {
    Image(node->Name().c_str(),path);
}
static __attribute__((naked)) void SetImage() {
    asm volatile("pushl 4(%esp);pushl %edi;call _Medal;addl $8,%esp;ret $4");
}
inline unsigned prepared;
inline void __fastcall Prepare(Text* path) {
    Check(path==&marker->Path(prepared++));
    Image(marker->Name().c_str(),path->c_str());
}
inline void __cdecl RefreshButton() { Check(prepared==4);prepared=0; }
struct Original {
    script32::State vm;
    campaignmenu::Panel panel;
    Node nodes[Count];
    Original() {
        game=&vm;
        prefs[0]=P(prefvt);
        prefvt[4]=P(reinterpret_cast<void*>(Integer));
        prefvt[16]=P(reinterpret_cast<void*>(Read));
        HookJump(0xaca9b0,reinterpret_cast<void*>(Preferences));
        HookJump(0xb27a70,reinterpret_cast<void*>(Tooltip));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(LabelText));
        HookJump(0xb17f00,reinterpret_cast<void*>(SetImage));
        HookJump(0xb28260,reinterpret_cast<void*>(Prepare));
        HookJump(0xb10000,reinterpret_cast<void*>(RefreshButton));
        stats32::PrepareValues(true);
        for (int j=0;j<Count;++j) stats32::Init(nodes[j].Name(),names[j]);
        Check(Call(0xc2b7a0)==self);
        Word(self)=P(panel.scene);
        Check(!vm.Run(setup));
    }
    ~Original() {
        Call(0xc2b8a0);
        Word(0x18ca540)=0;
    }
    void Test(Case t) {
        Word(0x18ca540)=t.Controller();
        current=t.Current();
        marker=nodes+7+t.Operation();
        panel.scene[3]=panel.scene[2];
        for (int j=0;j<Count;++j) if (t.Has(j)) panel.Add(nodes[j].data);
        Check(!vm.Run(t.Script().c_str()));
        auto* op=operations[t.Operation()];
        Call(0x405770,{0,self+8},{P(t.Faction()),U(std::strlen(t.Faction()))});
        Call(0x405770,{0,self+0x24},{P(op),U(std::strlen(op))});
        Word(self+0x68)=t.Level();
        label.clear();
        Call(0xc30d10,{},{self});
        if (!label.empty()) Label(label.c_str(),text.c_str());
        Call(0xc2da10,{0,self});
        Call(0xc2d900,{0,self});
        Check(!vm.Top() && !prepared);
    }
};
} // namespace campaigndisplay