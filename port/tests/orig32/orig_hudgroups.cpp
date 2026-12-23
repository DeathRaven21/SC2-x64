#include "frontend_scene.h"
#include "../hudgroups_fixture.h"

namespace hudgroups {
using frontend32::Byte;
using frontend32::Word;
constexpr U panel=0x152b838,layer=0x18f3aa8;
static frontend32::Scene scene;
static frontend32::Control items[7];
static U world[0x600/4]{},manager[2]{},ops[20]{},input[24]{},bound=0,cleanup=0;
static U __cdecl AtExit(U f) { cleanup=f;return 0; }
static U __stdcall Load(const char* alias,const char* name) {
    Check(!std::strcmp(alias,"group_selection") && !std::strcmp(alias,name));
    Mark('L');return scene.Address();
}
static void __stdcall Remove(const char* alias) {
    Check(!std::strcmp(alias,"group_selection"));
    Mark('R');
}
static void Bind(const char* name,U handler) {
    Check(!std::strcmp(name,action) && handler==0xbe33f0 && !bound);
    bound=handler;
}
static void __fastcall Drop(U,const char* name) { Check(!std::strcmp(name,action));bound=0; }
static void __cdecl Hide(U s) { Check(s==scene.Address());Mark('V',0); }
static void __cdecl Reveal(U s) { Check(s==scene.Address());Mark('V',1); }
static void Focus(U item) {
    Check(item==layer || item==items[0].Address() || !item);
    Mark('F',item==layer?0:item?1:2);
}
static void __cdecl HideWorld() { Mark('G',0); }
static void __cdecl ShowWorld() { Mark('G',1); }
static U __thiscall Input(void*) { return P(input); }
static void __stdcall Label(U item,stats32::Text* name,U script,U truncate) {
    Check(item==items[1].Address() && !script && !truncate);
    Text(name->c_str());
}
static void __stdcall Select(U player,U set,U end) {
    Check(player==P(world) && !Word(set+8) && end==1);
    Mark('C');
}
static void __cdecl Execute(const char* line) { Text(line); }
template<class F> static void Hook(U address,F f) { HookJump(address,reinterpret_cast<void*>(f)); }
struct Original {
    Original() {
        frontend32::Prepare();
        frontend32::registration=Bind;
        frontend32::focus=Focus;
        frontend32::localize=Localize;
        Hook(0xefdfec,AtExit);Call(0x1090cc0);
        Check(cleanup==0x10bfd50);Call(cleanup);
        Hook(0xb26ad0,Load);Hook(0xb26c20,Remove);Hook(0xb27250,Drop);
        Hook(0xc28290,HideWorld);Hook(0xc283f0,ShowWorld);
        Hook(0xb1b3d0,Label);Hook(0xa8c3f0,Select);Hook(0x421000,Execute);
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));
        Word(0x18ca770)=P(reinterpret_cast<void*>(Reveal));
        ops[14]=P(reinterpret_cast<void*>(Input));
        manager[0]=P(ops);Word(0x18ca5d0)=P(manager);
        Word(0x18ca63c)=P(world);
        for (U i=0;i<7;++i) items[i].Init(names[i]);
    }
    void Begin(Trial t) {
        Check(Call(0xbe3000)==panel);
        Byte(0x18ca540)=t.Pad();
        Byte(P(world)+0x560)=t.Hidden();
        Byte(P(input)+0x5c)=0;
        scene.Reset(t.Visible(),t.Active());
        for (U i=0;i<7;++i) {
            items[i].Flag(0x78)=1;
            if (t.Present(i)) scene.Add(items[i]);
        }
        Call(0xbe3040);
        if (t.Extra()) Call(0xbe3040);
        Check(bool(Word(panel))==t.Pad() && bool(bound)==t.Pad());
    }
    void Seed(U mask) {
        for (U i=0;i<3;++i) Call(0xbe2fa0+32*i,{(mask>>i)&1});
    }
    void Inspect() {
        U mask=0,visible=0;
        for (U i=0;i<3;++i) mask|=(Call(0xbe2fb0+32*i)&255)<<i;
        for (U i=0;i<7;++i) visible|=U(items[i].Flag(0x78))<<i;
        State(Byte(panel+4),Byte(panel+5),mask,Byte(P(input)+0x5c),visible);
    }
    void Press(U type,U button,U mods) {
        U event[20]{};
        event[0]=type;event[8]=mods;event[14]=button;
        Check(!frontend32::Dispatch(bound,items[0],event,"controller action argument"));
    }
    void Show(bool on) { Call(0xbe3140,{},{U(on)}); }
    void Clear() { Call(0xbe3380); }
    void End() {
        Call(0xbe3110);
        Check(!bound && !Word(panel));
        Call(0xbe3030);
    }
};
} // namespace hudgroups

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    return hudgroups::Run<hudgroups::Original>(argc,argv);
}
