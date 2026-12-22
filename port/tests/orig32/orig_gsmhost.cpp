#include "vfs.h"
#include "gsm_game.h"
#include "script_state.h"
#include "../gsmhost_fixture.h"
#include <cstdarg>

namespace gsmhost {
using bvser32::Word;
static Byte& B(U p) { return *reinterpret_cast<Byte*>(p); }
static U active;
static bool reject;
static int __cdecl Format(char* dest,size_t n,const char* format,va_list args) {
    return _vsnprintf(dest,n,format,args);
}
static void __stdcall Close(U mode) { Check(mode==0); }
static void __cdecl Reset() { Word(0x18f2088)=0; }
static bool __thiscall Start(void* p,U mode) {
    U game=P(p);
    std::printf(" h%u.%u.%u.%u",mode,B(game+0x80),unsigned(Word(0x18f2088)==active),B(game+16));
    return !reject;
}
struct Copy { U words[0x1b8/4]; };
static bool __stdcall Join(U player,Copy copy) {
    U game=P(&copy);
    std::printf(" j%u.%u.%u",Word(player+16),B(game+0x80),Word(game+32));
    Call(0xa77ab0,{},{game});
    return (Word(player+16)&1u)!=0;
}
static void ShowPlayer(const char* label,U p) {
    Display(label,Word(p+16),B(p+40),B(p+45),*reinterpret_cast<float*>(p+12));
}
struct Original {
    vfs32::Vfs files{{},"."};
    explicit Original(const char* dir) {
        files.Add(dir,"/lua",true);
        files.Add(dir,"/maps",true);
    }
    void Step(Input input) {
        U provider[0x658/4]{},profile[8]{},stats[0x138c/4]{};
        Word(0x18f207c)=P(provider);
        B(P(provider)+0x359)=input.Enabled();
        Word(P(provider)+0x654)=input.Profile()?P(profile):0;
        B(P(profile)+0x18)=input.Ready();
        profile[4]=P(stats);
        stats[0x1388/4]=Bits(input.Value(0));
        stats[0xb1c/4]=Bits(input.Value(1));
        B(0x18f2340)=input.Flag();
        reject=input.Reject();
        U s=active=Call(0xad53c0);
        Check(s);
        Word(0x18f2088)=input.Busy()?123:0;
        gsmgame::Record g;
        U base=P(&g);
        B(base+0x1a5)=input.Alt();
        B(base+0xd1)=input.Ranked();
        B(base+0x10)=input.First();
        auto put=[&](U at,const char* value) {
            Call(0x405770,{0,base+at},{P(value),U(std::strlen(value))});
        };
        put(0x64,"/maps/lobby.lua");
        put(0x48,"different_name");
        B(base+0x80)=77;
        B(base+0x25)=13;
        gsmgame::PlayerPair pair{1,{}};
        Word(P(&pair.data)+16)=29;
        B(P(&pair.data)+40)=1;
        U result[2]{};
        Check(Call(0xadd560,{base+0x18,0,0,0,P(result)},{P(&pair)})==P(result));
        gsmplayer::Record candidate;
        U p=P(&candidate);
        Word(p+16)=input.Id();
        B(p+40)=input.Slot();
        Word(p+12)=Bits(-39.75f);
        B(p+45)=input.First();
        bool ok=true;
        if (input.Mode()==0) ok=Call(0xad56d0,{0,base},{s,p})&255;
        else if (input.Mode()==1) ok=Call(0xad5bb0,{0,s},{base,p})&255;
        else ok=Call(0xad5ad0,{0,base,0,0,s},{p})&255;
        std::printf(" %u.%u.%d.%u.%u.%u.%u.%u",ok,B(s+0x298),int(Word(s+0x29c)),
                    unsigned(Word(0x18f2088)==s),B(s+0x28),B(s+0x98),B(s+0x3d),Word(s+0x38));
        ShowPlayer("in",p);
        ShowPlayer("local",Call(0xad81d0,{0,0,0,0,0,s}));
        U head=Word(s+0x34);
        for (U it=Word(head);it!=head;Call(0xa7c7d0,{0,0,P(&it)})) ShowPlayer("r",it+16);
        U rating=CallSSE(0xb02ef0,{0,0,0,0,P(provider)},{base});
        std::printf(" %08x %08x %08x",rating,stats[0x1388/4],stats[0xb1c/4]);
        Call(bvser32::Slot(s,2),{0,s},{1});
        Check(Word(0x18f2088)==(input.Busy()?123u:0u));
        Word(0x18f2088)=0;
        Word(0x18f207c)=0;
    }
};
} // namespace gsmhost
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    vfs32::Prepare(nullptr);
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xf21edc,reinterpret_cast<void*>(gsmhost::Format));
    HookJump(0xaea910,reinterpret_cast<void*>(gsmhost::Close));
    HookJump(0xaea9c0,reinterpret_cast<void*>(gsmhost::Reset));
    HookJump(0xaeab30,reinterpret_cast<void*>(gsmhost::Start));
    HookJump(0xaeaf00,reinterpret_cast<void*>(gsmhost::Join));
    int result=gsmhost::Run<gsmhost::Original>(argc,argv);
    disk32::Finish();
    return result;
}
