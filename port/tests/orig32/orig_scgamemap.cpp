#include "vfs.h"
#include "gsm_game.h"
#include "script_state.h"
#include "vector_length.h"
#include "custom_ai_options.h"
#include "../scgamemap_fixture.h"

namespace scgamemap {
using bvser32::Word;
static Byte& B(U p) { return *reinterpret_cast<Byte*>(p); }
static long long __cdecl Clock() { return 1; }
struct Original {
    vfs32::Vfs files{{},"."};
    explicit Original(const char* dir) {
        files.Add(dir,"/lua",true);
        files.Add(dir,"/maps",true);
    }
    void Step(Trial t) {
        U owner=Call(0xc942f0);
        Check(owner && bvser32::Slot(owner,1)==0xc91040);
        B(owner+0x298)=Active(t);
        U game=owner+0x18;
        auto path=t.Path();
        Call(0x405770,{0,game+0x64},{P(path.data()),U(path.size())});
        B(game+0x80)=71;
        B(game+0x25)=95;
        for (U j=0;j<Size(t);++j) {
            auto entry=t.Entry(false,j);
            gsmgame::PlayerPair pair{entry.slot,{}};
            U p=P(&pair.data);
            Word(p+16)=entry.id;
            B(p+40)=entry.slot;
            B(p+53)=entry.start;
            B(p+42)=Human(t,j);
            B(p+43)=Observer(t,j);
            auto name=Label(t,j);
            Call(0x405770,{0,p+64},{P(name.data()),U(name.size())});
            U result[2]{};
            Check(Call(0xadd560,{game+0x18,0,0,0,P(result)},{P(&pair)})==P(result));
        }
        bool ok=(Call(0xc91040,{0,owner})&255)!=0;
        Report(ok,B(game+0x80),B(game+0x25),Word(game+0x20));
        U end=Word(game+0x1c),node=Word(end);
        while (node!=end) {
            U p=node+16;
            Row(B(node+12),Word(p+16),B(p+40),B(p+53),B(p+42),B(p+43),gsmgame::Text(p+64));
            Call(0xa7c7d0,{0,0,P(&node)});
        }
        Call(0xc943f0,{0,owner},{1});
    }
};
} // namespace scgamemap

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    vfs32::Prepare(nullptr);
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xb81330,reinterpret_cast<void*>(scgamemap::Clock));
    customaioptions::MapCleanup(0xc96310,0xc96376);
    customaioptions::MapCleanup(0xc96620,0xc966a5);
    int result=gsmmap::Run<scgamemap::Original>(argc,argv);
    disk32::Finish();
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    vector32::expectedMessage="list<T> too long";
    unsigned full[]{0,0,0x18f9c18u};
    Call(0xc966c0,{0,P(full)});
    scgamemap::Check(vector32::captured);
    std::puts(vector32::expectedMessage);
    return result;
}
