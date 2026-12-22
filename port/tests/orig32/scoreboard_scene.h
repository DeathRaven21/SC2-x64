#pragma once
#include "frontend_scene.h"
#include "gsm_game.h"
#include "blueprint.h"
#include "../scoreboard_fixture.h"

namespace scoreboard {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f49f0,slot=0x18f4a64,rows=0x18f4a6c,order=0x18f4c0c,byArmy=0x18f4c1c;
constexpr U timers=0x18f4c98;
inline U wrapper,cleanup,handlers[5]{},drops=0,world[0x580/4]{},armies[11][0x1f0/4]{},refs[11]{};
inline frontend32::Scene scene;
inline frontend32::Control nodes[Count];
inline std::string labels[Count],textures[Count];
inline U Node(U k) { return nodes[k].Address(); }
inline Text& Field(U p) { return *reinterpret_cast<Text*>(p); }
inline int __cdecl ExitHandler(U fn) { cleanup=fn;return 0; }
inline U __cdecl Valid() { return 1; }
inline U __cdecl Lua() { return wrapper; }
inline U __cdecl Read(const char* path,U* env) {
    Check(!std::strcmp(path,"/lua/common/GameColors.lua"));
    U object[5]{};
    blueprint32::Get(wrapper,object,"palette");
    Call(0x426620,{0,P(env)},{P(object)});
    Call(0x422870,{0,P(object)});
    return 1;
}
inline U __thiscall Focused(U s) {
    Check(s==P(world));
    return trial.Focus()>=0?refs[trial.Focus()]:0;
}
inline U __stdcall Load(const char* alias,const char* name) { Loaded(alias,name);return scene.Address(); }
inline void __stdcall Remove(const char* alias) { Removed(alias); }
inline void Bind(const char* name,U fn) {
    constexpr U addr[]{0xc0aa20,0xc0aaa0,0xc0ab20,0xc0ac80,0xc0abd0};
    for (U i=0;i<5;++i) if (addr[i]==fn) {
        Check(!handlers[i] && !std::strcmp(name,actions[i]));
        handlers[i]=fn;
        return;
    }
    Check(false);
}
inline void __fastcall Drop(U,const char* name) {
    U i=drops++ + (trial.Pad()?3:0);
    Check(i<6 && !std::strcmp(name,actions[i]));
    if (i<5) handlers[i]=0;
}
inline void __cdecl Show(U s) { Check(s==scene.Address());std::printf(" show"); }
inline void __cdecl Hide(U s) { Check(s==scene.Address());std::printf(" hide"); }
inline U speaker=0;
inline void __stdcall Listen(U fn) { Check(fn==0xc09b60); speaker=fn; Listening(true); }
inline void __stdcall Ignore(U fn) { Check(fn==0xc09b60); speaker=0; Listening(false); }
inline void __cdecl HideWorld() { WorldHidden(true); }
inline void __cdecl ShowWorld() { WorldHidden(false); }
inline void __thiscall Play(U owner,const Text* cue) { Check(owner==0x18f0c20); Playing(cue->c_str()); }
inline void HandleFocus(U p) { Check(p==Node(Bg) || p==0x18f3aa8);Focus(p==Node(Bg)); }
inline void __stdcall Label(U p,const Text* text,U localize,U truncate) {
    U k=Word(p+4);
    Check(k<Count && !localize && bool(truncate)==(k<Bg && k%Stride==Name));
    labels[k].assign(text->c_str(),text->size);
}
extern "C" __attribute__((used)) inline void __cdecl SetScoreImage(U p,const char* value) {
    U k=Word(p+4);
    Check(k<Count);
    textures[k]=value;
}
static __attribute__((naked)) void Image() {
    asm volatile("pushl 4(%esp);pushl %edi;call _SetScoreImage;addl $8,%esp;ret $4");
}
static __attribute__((naked)) void Bar() {
    asm volatile("pushl %ecx;pushl %edi;call _SetScoreImage;addl $8,%esp;ret");
}
static __attribute__((naked)) void Fill() {
    asm volatile("movd %xmm1,0xf4(%eax);ret");
}
static __attribute__((naked)) void ButtonTextures() {
    asm volatile("pushl %edx;pushl %esi;call _SetScoreImage;addl $8,%esp;ret $12");
}

struct Original {
    script32::State vm;
    U audio[8]{},unused[64]{};
    Original() {
        frontend32::Prepare();
        stats32::PrepareValues(true);
        frontend32::registration=Bind;
        frontend32::localize=TextLookup;
        frontend32::focus=HandleFocus;
        HookJump(0xefdfec,reinterpret_cast<void*>(ExitHandler));
        HookJump(0xaea870,reinterpret_cast<void*>(Valid));
        HookJump(0xac1100,reinterpret_cast<void*>(Lua));
        HookJump(0x503090,reinterpret_cast<void*>(Read));
        HookJump(0x9b9480,reinterpret_cast<void*>(Focused));
        HookJump(0xb26ad0,reinterpret_cast<void*>(Load));
        HookJump(0xb26c20,reinterpret_cast<void*>(Remove));
        HookJump(0xb27250,reinterpret_cast<void*>(Drop));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(Label));
        HookJump(0xb17f00,reinterpret_cast<void*>(Image));
        HookJump(0xb254f0,reinterpret_cast<void*>(Bar));
        HookJump(0xb25750,reinterpret_cast<void*>(Fill));
        HookJump(0xb102c0,reinterpret_cast<void*>(ButtonTextures));
        HookJump(0xa9ace0,reinterpret_cast<void*>(Listen));
        HookJump(0xa9ad20,reinterpret_cast<void*>(Ignore));
        HookJump(0xc28290,reinterpret_cast<void*>(HideWorld));
        HookJump(0xc283f0,reinterpret_cast<void*>(ShowWorld));
        HookJump(0xbe0920,reinterpret_cast<void*>(Start));
        Word(0x18f0c20)=P(audio);
        audio[7]=P(reinterpret_cast<void*>(Play));
        Word(0x18ca770)=P(reinterpret_cast<void*>(Show));
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));
        wrapper=P(vm.wrapper);
        Check(!vm.Run(skirmishflags::script));
        Check(!vm.Run("function LOC(v) return 'Translated '..v end"));
        Call(0x1066560);
        for (U j=0;j<2;++j) {
            U previous=Word(0x1528298);
            U entry=Call(j?0x10919f0:0x10919e0);
            Check(entry==(j?0x18f4ca4u:0x18f49ccu) && Word(0x1528298)==entry && Word(entry+16)==previous);
            Form(reinterpret_cast<const char*>(Word(entry+4)),reinterpret_cast<const char*>(Word(entry+8)),
                 reinterpret_cast<const char*>(Word(entry+12)),j);
            Check(Word(entry+20)==(j?0xc0ae10u:0xc0ad10u) && !Word(entry+24));
        }
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        Check(!vm.Top());
        for (U k=0;k<Count;++k) {
            nodes[k].Init(Key(k).c_str());
            Word(Node(k)+4)=k;
        }
    }
    void Begin() {
        Byte(0x18f253c)=0;
        scene.Reset(trial.Visible(),trial.Active());
        for (U k=0;k<Count;++k) {
            Byte(Node(k)+0x78)=trial.Shown(k);
            Word(Node(k)+0x50)=Word(Node(k)+0xf4)=0;
            labels[k].clear();
            textures[k].clear();
            if (trial.Has(k)) scene.Add(nodes[k]);
        }
        Word(Node(Bg)+8)=20;Word(Node(Bg)+12)=30;
        Word(Node(Bg)+16)=300;Word(Node(Bg)+20)=trial.Bottom();
        Word(0x18ca63c)=trial.World()?P(world):0;
        Byte(0x18ca540)=trial.Pad();
        Byte(P(world)+0x4be)=trial.Multi();
        Byte(P(world)+0x560)=trial.Hidden();
        Word(P(world)+0x4c0)=U(trial.Focus());
        Word(P(world)+0x408)=P(refs);
        Word(P(world)+0x40c)=P(refs+trial.Armies());
        Word(P(world)+0x410)=P(refs+11);
        for (U j=0;j<trial.Armies();++j) {
            auto a=refs[j]=P(armies[j]);
            Word(a)=j;
            Byte(a+0x3c)=trial.Civilian(j);
            stats32::Init(Field(a+0x20),trial.Player(j).c_str());
            Word(a+0x188)=U(trial.Race(j));
        }
        gsmgame::Record game;
        auto g=P(&game);
        Byte(g+0xdd)=trial.Campaign();
        Call(0x405770,{0,g+0xa0},{P(trial.Victory()),U(std::strlen(trial.Victory()))});
        for (U j=0;j<trial.Rows();++j) {
            gsmgame::PlayerPair pair{j,{}};
            auto p=P(&pair.data);
            Word(p+0x10)=trial.PlayerId(j);
            Word(p+0x14)=j;
            Word(p+0x1c)=U(trial.Color(j));
            Word(p+0x24)=U(trial.TeamId(j));
            Byte(p+0x28)=j;
            Byte(p+0x29)=trial.Race(j);
            Byte(p+0x2a)=trial.Human(j);
            Byte(p+0x2b)=trial.Observer(j);
            U out[2]{};
            Check(Call(0xadd560,{g+0x18,0,0,0,P(out)},{P(&pair)})==P(out));
        }
        Word(P(world)+0x564)=Word(0x18f60b4)=Call(0xad5420,{},{g,0});
        drops=0;
        std::memset(reinterpret_cast<void*>(self),0,timers+12-self);
        Call(0x10919c0);
        Check(cleanup==0x10c00b0 && !Call(0xc07740) && Call(0xc07730)==timers);
        Check(!Byte(slot+4) && !Word(order+4) && !Word(order+8));
        for (U map:{byArmy,0x18f4c60u,timers}) {
            U h=Word(map+4);
            Check(h && Word(h)==h && Word(h+4)==h && Word(h+8)==h && !Word(map+8));
        }
        for (U row=rows;row<order;row+=0x34) {
            Check(Word(row)==~U(0));
            for (U k=4;k<0x34;k+=4) Check(!Word(row+k));
        }
        Call(0xc07b50);
        // The PC binary still writes to its desktop challenge pointer in
        // controller mode. Keep it detached from the controller scene.
        if (trial.Pad()) Word(0x18f4c7c)=P(unused);
        Check(bool(Call(0xc07740))==trial.Loads());
        for (U i=0;i<5;++i) Check(bool(handlers[i])==(trial.Loads() && (i>=3)==trial.Pad()));
    }
    void Script(const char* code) { Check(!vm.Run(code)); }
    void Close() { Call(0xc0a8e0); }
    void Dispatch(U id,Event e,U source=Bg) {
        U event[16]{U(e.type)};
        event[6]=U(e.key);
        event[10]=U(e.axis);
        event[11]=(U(e.x)&65535)|(U(e.y)<<16);
        event[14]=U(e.button);
        Check(id<5 && handlers[id]);
        bool result=frontend32::Dispatch(handlers[id],nodes[source],event,"scoreboard event argument");
        std::printf(" a%u.%d",id,result);
    }
    void Snapshot() {
        Check(Call(0xc07740)==scene.Address());
        std::printf(" n%d",Byte(0x18f253c));
        U begin=Word(order+4),count=(Word(order+8)-begin)/4;
        State(Byte(slot+4),Byte(0x18f4c6c),scene.Visible(),int(Word(Node(Bg)+20)),count,int(Word(0x18f4c58)));
        Check(count==trial.Rows() && Word(byArmy+8)>=count);
        for (U j=0;j<count;++j) {
            U p=Word(begin+j*4);
            Player(int(Word(p)),Field(p+4).c_str(),int(Word(p+0x20)),Field(p+0x24).c_str(),
                   Field(p+0x40).c_str(),Byte(p+0x5c),int(Word(p+0x60)),int(Word(p+0x64)),Byte(p+0x68));
            if (trial.type==Init) Check(Word(Call(0xc0b060,{byArmy,P(&j)}))==p);
        }
        for (U j=0;j<count;++j) {
            U r=rows+0x34*j;
            U offset[]{4,8,12,20,24,28,32,36,40,44,48};
            for (U k=0;k<Stride;++k)
                Check(Word(r+offset[k])==(k==Background && !trial.Pad()?0:Node(j*Stride+k)));
            auto ptr=Word(Node(j*Stride+Group)+0x50);
            int index=-1;
            for (U k=0;k<count;++k) if (ptr==Word(begin+k*4)) index=int(k);
            std::printf(" r%d,%d",int(Word(r)),index);
        }
        std::printf(" e");
        for (U k=0;k<Count;++k) Item(k,Byte(Node(k)+0x78),labels[k],textures[k],Word(Node(k)+0xf4));
    }
    void Finish() {
        if (trial.Loads()) {
            Call(0xc08c00);
            Check(!Call(0xc07740) && !Byte(slot+4) && Word(order+4)==Word(order+8) && drops==3);
            for (U h:handlers) Check(!h);
        }
        Call(0x10c00b0);
        Check(!Word(order+4) && !Word(order+8) && !Word(order+12));
        for (U map:{byArmy,0x18f4c60u,timers}) Check(!Word(map+4) && !Word(map+8));
        for (U j=0;j<trial.Armies();++j) stats32::Take(Field(refs[j]+0x20));
        U session=Word(0x18f60b4);
        Word(0x18f60b4)=0;
        Call(bvser32::Slot(session,2),{0,session},{1});
        Check(!vm.Top());
    }
};
} // namespace scoreboard
