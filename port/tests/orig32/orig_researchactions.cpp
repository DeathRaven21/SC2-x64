#include "research_panel.h"
#include "console.h"
#include "../researchactions_fixture.h"

namespace researchactions {
using bvser32::Word;
static void __cdecl Refresh() {}
static void __stdcall RefreshItem(U) {}
static U focus[32],disabled[80],icon[80];
static char normal[24],pressed[24];

static U __thiscall Focus(void*) { return P(focus); }
static const char* Text(const U* s) {
    return s[6]>=16 ? reinterpret_cast<const char*>(s[1]):reinterpret_cast<const char*>(s+1);
}
static void __thiscall Voice(void*,const U* s) { Sound(Text(s)); }
static void __cdecl Click(U,U,U tag,U a,U b,U c,U d,U length,U capacity) {
    U value[]{tag,a,b,c,d,length,capacity};
    Sound(Text(value));
}
static U __stdcall Lookup(U,const char* name) {
    if (std::strstr(name,"disabled")) return P(disabled);
    if (std::strstr(name,"icon")) return P(icon);
    return 0;
}
static void __stdcall Mark(U,U) {}
static void __stdcall Texture(const char* down,const char* up,const char*) {
    std::strcpy(normal,up);
    std::strcpy(pressed,down);
}
static void SetText(U* s,const char* data) {
    std::strcpy(reinterpret_cast<char*>(s+1),data);
    s[5]=U(std::strlen(data));
    s[6]=15;
}

static U __cdecl LockHelper(U state) { return Call(0xc02db0,{Word(state+0x7c)}); }
struct Player : Original {
    U expanded[0x590/4]{},window[0x60/4]{},tip[0x60/4]{};
    U keyboard[1]{},slots[15]{},audio[8]{};
    U head[18]{},cues[2][18]{};
    explicit Player(const Plan& plan):Original(plan) {
        auto* command=console32::FindCommand("ToggleResearchMenu");
        if (!command) std::abort();
        if (plan.index==0) std::printf("%s %s ",command->name,command->help);
        // Alternate the public Lua thunk and its wrapper-state specialization.
        Word(0x18f4768)=plan.index%2 ? 0xc02d20 : P(reinterpret_cast<void*>(&LockHelper));
        std::memcpy(expanded,view.data,sizeof(view.data));
        Word(0x18ca63c)=P(expanded);
        keyboard[0]=P(slots);
        slots[14]=P(reinterpret_cast<void*>(&Focus));
        Word(0x18ca5d0)=P(keyboard);
        audio[7]=P(reinterpret_cast<void*>(&Voice));
        Word(0x18f0c20)=P(audio);
        Word(0x18f458c)=P(window);
        Word(0x18f4590)=P(tip);
        Word(0x18f462c)=15;
        for (U i=0;i<5;++i) Word(0x18f46ec+4*i)=i+1;
        blueprint32::Get(P(ui.wrapper),reinterpret_cast<U*>(0x18f45d0),"frames");
        head[17]=0x101;
        head[0]=head[1]=P(cues[0]); head[2]=P(cues[1]);
        cues[0][0]=cues[0][1]=P(head); cues[0][2]=P(cues[1]); cues[0][17]=1;
        cues[1][0]=cues[1][2]=P(head); cues[1][1]=P(cues[0]);
        SetText(cues[0]+3,"buy"); SetText(cues[0]+10,"ok");
        SetText(cues[1]+3,"failure"); SetText(cues[1]+10,"miss");
        Word(0x18f4734)=P(head);
        Word(0x18f4738)=2;
    }
    ~Player() {
        Word(0x18f4734)=Word(0x18f4738)=Word(0x18f4590)=0;
        Word(0x18ca5d0)=Word(0x18f0c20)=0;
        blueprint32::Release(reinterpret_cast<U*>(0x18f45d0));
    }
    void State() { Show(Word(0x18f4588)&255); Show(Word(0x18f4704)>>24); }
    void Gates(bool ready,bool hud,bool blocked) {
        Word(0x18f458c)=ready?P(window):0;
        Word(0x18f3d14)=hud;
        expanded[0x560/4]=blocked;
    }
    void Lock(bool value) { Call(0xbf81c0,{U(value)}); State(); }
    void Tab() { console32::ExecuteCommand("ToggleResearchMenu"); State(); }
    void Button(U address,U action,U index=0) {
        U event[16]{},item[0xb0/4]{};
        event[0x18/4]=action;
        auto* node=tech[index].node;
        auto* s=node+4;
        item[0x50/4]=node[3];
        std::memcpy(item+0x58/4,s,28);
        Show(Call(address,{},{P(item),P(event),s[0],s[1],s[2],s[3],s[4],s[5],s[6]})&255);
    }
    void Hud(U action) { Button(0xbe4fe0,action); State(); }
    void Close(U action) { Button(0xc02380,action); State(); }
    void Buy(U action,U index) { Button(0xc027e0,action,index); }
    void Cells() {
        for (auto& source:tech) {
            U item[0xb0/4]{};
            item[0x50/4]=source.node[3];
            std::memcpy(item+0x58/4,source.node+4,28);
            std::strcpy(normal,"off");
            std::strcpy(pressed,"off");
            icon[0xc4/4]=0;
            Call(0xbfe220,{0,P(item)},{0});
            Show(icon[0xc4/4]);
            Show((item[0x9c/4]>>8)&255);
            std::printf("%s/%s ",normal,pressed);
        }
    }
};
} // namespace researchactions

int main(int argc,char** argv) {
    using namespace researchactions;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    army32::RegisterConstants();
    Call(0xb661b0);
    clients::Init();
    Call(0x1066560);
    for (auto ctor:{0x108e0e0,0x108e0f0,0x108e100,0x108e110,0x108e120,0x108e130,0x108e140,0x10915a0})
        Call(ctor);
    console32::PrepareOutput();
    Call(0x417a30); Call(0x420030); Call(0x10915b0);
    // Keep visibility, button state selection, sound lookup and orders live.
    // Synthetic widgets replace window lookups, repainting and sound playback.
    for (auto addr:{0xbfe960,0xbfde40,0xbfd9c0,0xb10000,0xa3c9b0,0xbf2ee0,0xbfb040,0xbfb350})
        HookJump(addr,reinterpret_cast<void*>(Refresh));
    for (auto addr:{0xbfea90,0xc00440,0xbfb400})
        HookJump(addr,reinterpret_cast<void*>(RefreshItem));
    HookJump(0xb20fc0,reinterpret_cast<void*>(Lookup));
    HookJump(0xb121c0,reinterpret_cast<void*>(Mark));
    HookJump(0xb102c0,reinterpret_cast<void*>(Texture));
    HookJump(0xb0ec80,reinterpret_cast<void*>(Click));
    int result=Execute<Player>(argc,argv);
    army32::ReleaseConstants();
    return result;
}
