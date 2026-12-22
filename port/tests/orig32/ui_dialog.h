#pragma once
#include "campaign_menu.h"
#include "../uidialog_fixture.h"
#include <cstdarg>

namespace uidialog {
using campaignmenu::Byte;
using campaignmenu::Word;
using Text=stats32::Text;
constexpr U panel=0x18cadf4,focused=0x18f252c,world=0x18f3aa8;
struct Widget {
    U data[40]{},children[8]{};
    std::string label,texture;
    Text& Title() { return *reinterpret_cast<Text*>(data+22); }
    Widget() { Title().capacity=15;data[10]=data[11]=P(children); }
    ~Widget() { stats32::Take(Title()); }
    void Add(Widget& child) { Word(data[11])=P(&child);data[11]+=4; }
};
struct Panel {
    U scene[0x44/4]{},list[43]{};
    Widget nodes[43];
    void Init(Case t,unsigned s) {
        scene[2]=scene[3]=P(list);scene[4]=P(list+43);
        Byte(P(scene)+0x24)=t.Visible(s);
        Byte(P(scene)+0x25)=t.Active(s);
        for (unsigned n=s==2?35:0;n<(s==2?43:35);++n) {
            auto& node=nodes[n];
            stats32::Init(node.Title(),Name(n).c_str());
            Byte(P(node.data)+0x78)=t.Visible(n);
            if (t.Present(n)) { Word(scene[3])=P(node.data);scene[3]+=4; }
            if (int parent=Parent(n);parent>=0) nodes[parent].Add(node);
        }
    }
};
inline Panel* screens;
inline int PanelId(U p) { return int(reinterpret_cast<Panel*>(p)-screens); }
inline int FocusId(U p) {
    if (!p) return -1;
    if (p==world) return 2;
    return p==P(screens[0].nodes)?0:1;
}
inline U __stdcall Load(const char* name,const char* file) { return P(&screens[Alias(name,file)]); }
inline void __stdcall Unload(const char* name) { Drop(name); }
inline void __fastcall Unbind(U,const char* name) { Drop(name); }
inline void __cdecl Hide(U p) { std::printf(" hide%d",PanelId(p)); }
inline void __cdecl Reveal(U p) { std::printf(" show%d",PanelId(p)); }
inline void __fastcall Raise(U,U p) { std::printf(" top%d",PanelId(p)); }
inline void __cdecl Pause() { std::printf(" pause1"); }
inline void __cdecl Resume() { std::printf(" pause0"); }
inline void __cdecl Restore() { std::printf(" restore"); }
inline void __thiscall Sound(U owner,Text* text) { Check(owner==0x18f0c20);Play(text->c_str()); }
inline void __stdcall Label(Widget* item,const Text* value,U a,U b) {
    Check(!a && !b);item->label=value->c_str();
}
extern "C" __attribute__((used)) inline void __cdecl DialogImage(Widget* item,const char* path) {
    item->texture=path;
}
static __attribute__((naked)) void SetImage() {
    asm volatile("pushl 4(%esp);pushl %edi;call _DialogImage;addl $8,%esp;ret $4");
}
extern "C" __attribute__((used)) inline void __cdecl DialogFocus(U p) {
    Word(focused)=p;
    std::printf(" focus%d",FocusId(p));
}
static __attribute__((naked)) void Focus() {
    asm volatile("pushl %esi;call _DialogFocus;addl $4,%esp;ret");
}
constexpr U actions[]={0xc88980,0xc88a10,0xc88aa0,0xc88b30};
extern "C" __attribute__((used)) inline void __cdecl DialogBind(const char* name,U address) {
    for (unsigned n=0;n<4;++n) if (address==actions[n]) { Bind(name,n);return; }
    Check(false);
}
static __attribute__((naked)) void Register() {
    asm volatile("pushl 4(%esp);pushl %edi;call _DialogBind;addl $8,%esp;ret $4");
}
inline int __cdecl Format(char* dest,size_t size,const char* format,va_list args) {
    return _vsnprintf(dest,size,format,args);
}
template<unsigned n> void __cdecl Callback() {
    Check(!Byte(panel+12));
    std::printf(" press%u",n);
}
inline void Redirect() {
    bvser32::Redirect();
    HookJump(0xf21edc,reinterpret_cast<void*>(Format));
    HookJump(0xb27830,reinterpret_cast<void*>(campaignmenu::Resolve));
    HookJump(0xb26ad0,reinterpret_cast<void*>(Load));
    HookJump(0xb26c20,reinterpret_cast<void*>(Unload));
    HookJump(0xb27110,reinterpret_cast<void*>(Register));
    HookJump(0xb27250,reinterpret_cast<void*>(Unbind));
    HookJump(0xb26e50,reinterpret_cast<void*>(Raise));
    HookJump(0xb28320,reinterpret_cast<void*>(Focus));
    HookJump(0xb17f00,reinterpret_cast<void*>(SetImage));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(Label));
    HookJump(0xa89c80,reinterpret_cast<void*>(Pause));
    HookJump(0xa89d30,reinterpret_cast<void*>(Resume));
    HookJump(0xc283f0,reinterpret_cast<void*>(Restore));
    Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));
    Word(0x18ca770)=P(reinterpret_cast<void*>(Reveal));
    static U methods[8]{};
    methods[7]=P(reinterpret_cast<void*>(Sound));
    Word(0x18f0c20)=P(methods);
}

struct Original {
    Case t;
    Panel panels[3];
    explicit Original(Case trial):t(trial) {
        screens=panels;
        for (unsigned s=0;s<3;++s) panels[s].Init(t,s);
        std::memset(reinterpret_cast<void*>(panel),0,0x28);
        Byte(0x18ca540)=t.Controller();
        Byte(0x18f25ac)=t.Blocked();
        Byte(0x18f77c4)=t.ControllerBlocked();
        Word(0x18ca63c)=t.HasSession()?P(this):0;
        Word(focused)=t.World()?world:0;
        Word(0x18f3b28)=t.Restore()?P(this):0;
    }
    void Initialize() { Call(0xc87b50); }
    void Shutdown() {
        Call(0xc87d80);
        Check(!Word(panel) && !Word(panel+4) && !Word(panel+8) && !Byte(panel+13));
    }
    void Visible(bool show) { Call(0xc87f20,{},{U(show)}); }
    void Wait(bool show) { Call(0xc886c0,{0,U(show)}); }
    void ShowText() { Call(0xc88060,{P("text only")}); }
    void Show() {
        auto callback=[&](U n) {
            void (*table[])()={Callback<0>,Callback<1>,Callback<2>};
            return t.Callback(n)?P(reinterpret_cast<void*>(table[n])):0;
        };
        Call(0xc88080,{},{P(message),P(t.Label(0)),callback(0),P(t.Label(1)),callback(1),
                            P(t.Label(2)),callback(2),t.Tutorial(),t.Wait(),t.Pause()});
    }
    void Press(unsigned n) { Call(0xc887e0+32*n); }
    void Action() {
        U event[32]{};
        event[0]=t.Type();event[6]=t.Key();event[14]=t.Button();
        Check(!(Call(actions[t.Action()],{},{0,P(event),0,0,0,0,0,0,15})&255));
    }
    void Update(float delta) {
        Call(0xc87df0,{},{Bits(delta)});
        for (unsigned n=35;n<43;++n) std::printf("%c",Texture(panels[2].nodes[n].texture));
    }
    void Dump() {
        float remaining;
        std::memcpy(&remaining,reinterpret_cast<void*>(panel+20),4);
        State(Byte(panel+12),Byte(panel+13),Word(panel+16),remaining,FocusId(Word(focused)));
        for (auto& p:panels) std::printf("%d",int(Byte(P(p.scene)+0x24)));
        for (unsigned s=0;s<2;++s)
            for (unsigned n=0;n<35;++n) {
                auto& widget=panels[s].nodes[n];
                Node(Byte(P(widget.data)+0x78),widget.label);
            }
    }
};
} // namespace uidialog