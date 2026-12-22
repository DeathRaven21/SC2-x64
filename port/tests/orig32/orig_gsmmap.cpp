#include "vfs.h"
#include "gsm_game.h"
#include "script_state.h"
#include "../gsmmap_fixture.h"
#include <cstdarg>

namespace gsmmap {
using bvser32::Word;
static Byte& B(U address) { return *reinterpret_cast<Byte*>(address); }
static int __cdecl Format(char* dest,size_t n,const char* format,va_list args) {
    return _vsnprintf(dest,n,format,args);
}
static Player Read(U p) { return {Word(p+16),B(p+40),B(p+53)}; }
static void __cdecl Added(U p) { Read(p).Print(2); }
static void __cdecl Updated(U p) { Read(p).Print(3); }
static void __cdecl Removed(U p,U reason) { Read(p).Print(4,reason); }
static void __cdecl Changed() { std::printf(" game"); }
static void SetGame(U base,Trial t,bool old) {
    auto put=[&](U offset,const std::string& s) {
        Call(0x405770,{0,base+offset},{P(s.c_str()),U(s.size())});
    };
    put(0x48,t.Map(old));
    put(0x64,old?"/maps/group.lua":t.Path());
    B(base+0x80)=old?43:71;
    for (U j=0;j<t.Size(old);++j) {
        auto p=t.Entry(old,j);
        gsmgame::PlayerPair pair{p.slot,{}};
        U record=P(&pair.data);
        Word(record+16)=p.id;
        B(record+40)=p.slot;
        B(record+53)=p.start;
        U result[2]{};
        Check(Call(0xadd560,{base+0x18,0,0,0,P(result)},{P(&pair)})==P(result));
    }
}
struct Original {
    vfs32::Vfs files{{},"."};
    explicit Original(const char* dir) {
        files.Add(dir,"/lua",true);
        files.Add(dir,"/maps",true);
    }
    void Step(Trial t) {
        gsmgame::Record previous,next;
        SetGame(P(&previous),t,!t.Direct());
        U s=Call(0xad5420,{},{P(&previous),t.i});
        Check(s);
        auto add=[&](U kind,auto fn) {
            Check(Call(0xad4eb0,{0,s},{kind,P(reinterpret_cast<void*>(fn))})&255);
        };
        add(2,Added);
        add(3,Updated);
        add(4,Removed);
        add(7,Changed);
        if (t.Direct()) std::printf(" direct%u",Call(0xad95e0,{0,s})&255);
        else {
            SetGame(P(&next),t,false);
            Check(Call(0xadbbd0,{0,s},{P(&next)})&255);
        }
        std::printf(" =%u.%u.%s",B(s+0x98),Word(s+0x38),gsmgame::Text(s+0x7c).c_str());
        Call(bvser32::Slot(s,2),{0,s},{1});
    }
};
} // namespace gsmmap

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    vfs32::Prepare(nullptr);
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xf21edc,reinterpret_cast<void*>(gsmmap::Format));
    int result=gsmmap::Run<gsmmap::Original>(argc,argv);
    disk32::Finish();
    return result;
}
