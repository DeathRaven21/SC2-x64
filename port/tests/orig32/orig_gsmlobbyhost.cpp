#include "vfs.h"
#include "gsm_adapter.h"
#include "script_state.h"
#include "../gsmlobbyhost_fixture.h"
#include <cstdarg>

namespace gsmlobbyhost {
using gsmadapter32::link;
using gsmadapter32::Field;
using gsmadapter32::B;
using bvser32::Word;
static U instance;
static U __cdecl Make() { Created();return Call(0xad53c0); }
static U __cdecl Connector() { Open();return instance; }
static U __cdecl User() { return 0; }
static U __thiscall Name(U* out) {
    auto* name=static_cast<char*>(std::malloc(12));
    std::memcpy(name,"host-player",12);
    *out=P(name);
    return P(out);
}
static bool __stdcall Accept(U flag,U channel,Id session,Id id) {
    Joined(flag!=0,channel&255,session,id);
    return true;
}
static int __cdecl Format(char* dest,size_t n,const char* format,va_list args) {
    return _vsnprintf(dest,n,format,args);
}
static void Dump(U player,U actor) {
    Candidate(Word(player+16),B(player+40),B(player+45),B(actor+0x98),Word(player+12));
}
struct Original {
    vfs32::Vfs files{{},"."};
    explicit Original(const char* dir) {
        files.Add(dir,"/lua",true);
        files.Add(dir,"/maps",true);
    }
    void Step(Input input) {
        Trial t{input};
        gsmadapter32::Adapter adapter;
        U provider[0x670/4]{},old=Field(0x1c);
        U control[3]{0,1,2},probe[3]{0x134259c,0,0};
        if (t.Live()) {
            probe[1]=P(probe);
            probe[2]=P(control);
        }
        instance=P(probe);
        Field(0x1c)=P(provider);
        Field(0x24)=P((void*)Make);
        Field(0x10)=3;
        gsmgame::Record game;
        gsmplayer::Record player;
        U g=P(&game),p=P(&player);
        auto put=[&](U at,const char* text) {
            Call(0x405770,{0,g+at},{P(text),U(std::strlen(text))});
        };
        put(0x64,"/maps/lobby.lua");
        put(0x48,"lobby");
        B(g+0x80)=77;
        Word(g)=0x189;
        Word(g+4)=0x12456780;
        Word(g+8)=input.i;
        Word(g+12)=0x4e51;
        Word(g+0x40)=211;
        B(p+40)=input.Slot();
        Word(p+16)=input.Id();
        B(p+45)=input.First();
        if (t.Phase()==2) {
            U actor=Call(0xad53c0);
            std::printf(" joined%u",Call(0xad5ad0,{0,g,0,0,actor},{p})&255);
            Dump(link+0x174,actor);
            Call(bvser32::Slot(actor,2),{0,actor},{1});
        } else if (t.Phase()) {
            Field(12)=t.Phase();
            if (t.Existing()) Field(0x28)=Call(0xad53c0);
        }
        auto show=[&] { State(Field(12),Field(0x28)!=0,B(link+0x224),Field(0x30) && control[1]); };
        show();
        if (t.EarlyRelease()) Call(0xaeebc0,{0,0,0,0,link});
        show();
        U actor=Call(0xaeec40,{0,g},{p});
        std::printf(" result%u",actor!=0);
        if (actor) {
            Check(actor==Field(0x28));
            Dump(Call(0xad81d0,{0,0,0,0,0,actor}),actor);
        }
        show();
        Call(0xaeebc0,{0,0,0,0,link});
        show();
        if (U current=Field(0x28)) Call(bvser32::Slot(current,2),{0,current},{1});
        Field(0x24)=0;
        if (Field(0x30)) Call(0x4a6cc0,{link+0x2c});
        Field(0x2c)=Field(0x30)=0;
        Check(control[1]==1 && control[2]==2);
        Field(0x1c)=old;
    }
};
} // namespace gsmlobbyhost
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    vfs32::Prepare(nullptr);
    gsmadapter32::Prepare();
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    SetImport(0x10c5b30,reinterpret_cast<void*>(gsmlobbyhost::User));
    HookJump(0xf21edc,reinterpret_cast<void*>(gsmlobbyhost::Format));
    HookJump(0x4ae830,reinterpret_cast<void*>(gsmlobbyhost::Connector));
    HookJump(0xb02e40,reinterpret_cast<void*>(gsmlobbyhost::Name));
    HookJump(0xb02c30,reinterpret_cast<void*>(gsmlobbyhost::Closed));
    HookJump(0xaffd30,reinterpret_cast<void*>(gsmlobbyhost::Accept));
    int result=gsmhost::Run<gsmlobbyhost::Original>(argc,argv);
    disk32::Finish();
    return result;
}
