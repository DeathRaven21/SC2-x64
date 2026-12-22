#include "gsm_game.h"
#include "../gsmslots_fixture.h"
#include <windows.h>

namespace gsmslots {
using bvser32::Word;
static Byte& B(U p) { return *reinterpret_cast<Byte*>(p); }
static Player Read(U p) {
    return {Word(p+16),int(Word(p+36)),B(p+40),B(p+53),bool(B(p+42)),bool(B(p+43))};
}
static void Write(U p,const Player& v) {
    Word(p+16)=v.id;
    Word(p+36)=U(v.team);
    B(p+40)=v.slot;
    B(p+53)=v.start;
    B(p+42)=v.human;
    B(p+43)=v.observer;
}
static U current;
static int __cdecl Format(char* dest,size_t n,const char* format,va_list args) {
    return _vsnprintf(dest,n,format,args);
}
static U __cdecl Publish() {
    std::printf(" p%x.%u.%u",Word(current+0x40),B(current+0x3d),Word(current+0x38));
    return 0;
}
static U __stdcall Remove(U p,U r) {
    std::printf(" x%u",r);
    Read(p).Print();
    return 0;
}
static U __stdcall Trim(U p) { std::printf(" t%u",Word(p+16));return 0; }
template<U N> static void __cdecl Added(U p) {
    std::printf(" a%u.%s",N,gsmgame::Text(p+64).c_str());
    Read(p).Print();
}
struct Original {
    gsmplayer::Record candidate;
    U s;
    explicit Original(Input t) {
        gsmgame::Record g;
        U base=P(&g);
        B(base+0x25)=t.Humans();
        Word(base+0x28)=t.Mask();
        Word(base+0x40)=0x12340000u+t.LastSlot();
        B(base+0x80)=t.Starts();
        for (U j=0;j<t.Count();++j) {
            auto p=t.Entry(j);
            gsmgame::PlayerPair pair{p.slot,{}};
            Write(P(&pair.data),p);
            U result[2]{};
            Check(Call(0xadd560,{base+0x18,0,0,0,P(result)},{P(&pair)})==P(result));
        }
        Write(P(&candidate),t.Candidate());
        current=s=Call(0xad5420,{},{base,t.Local()});
        Check(s);
        if (t.Guest()) {
            gsmplayer::Record me;
            Word(P(&me)+16)=t.Local();
            Check(Call(0xad5d30,{0,s},{base,P(&me)})&255);
        }
        for (auto fn:{Added<0>,Added<1>})
            Check(Call(0xad4eb0,{0,s},{2,P(reinterpret_cast<void*>(fn))})&255);
    }
    ~Original() { Call(bvser32::Slot(s,2),{0,s},{1});current=0; }
    bool Do(Input t,U& reason) {
        switch (t.Mode()) {
            case 0: return Call(0xad6010,{0,s},{t.Slot()})&255;
            case 1: return Call(0xad6150,{},{s,t.Slot(),P(&reason)})&255;
            case 2: return Call(0xad5dd0,{},{s,P(&candidate),P(&reason)})&255;
            case 3: return Call(0xad58b0,{0,s},{P(&candidate),P(&reason)})&255;
            case 4: return Call(0xad63a0,{0,s})&255;
            case 5: return Call(0xad6280,{0,s})&255;
            default: Call(0xad92f0,{0,s});return true;
        }
    }
    void Show() {
        Read(P(&candidate)).Print();
        gsmplayer::Record copy;
        Write(P(&copy),Read(P(&candidate)));
        for (Byte index:{0,1,2,4,7,19}) {
            std::printf(" r%u",Call(0xad8100,{},{s,index,P(&copy)})&255);
            Read(P(&copy)).Print();
        }
        std::printf(" =%x.%u.%u",Word(s+0x40),B(s+0x3d),Word(s+0x38));
        U head=Word(s+0x34);
        for (U it=Word(head);it!=head;Call(0xa7c7d0,{0,0,P(&it)})) {
            std::printf(" #%u.%s",B(it+12),gsmgame::Text(it+80).c_str());
            Read(it+16).Print();
        }
    }
};
} // namespace gsmslots
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xf21edc,reinterpret_cast<void*>(gsmslots::Format));
    HookJump(0xaee4c0,reinterpret_cast<void*>(gsmslots::Publish));
    HookJump(0xaeb360,reinterpret_cast<void*>(gsmslots::Remove));
    HookJump(0xaeb5f0,reinterpret_cast<void*>(gsmslots::Trim));
    return gsmslots::RunAll<gsmslots::Original>(argc,argv);
}
