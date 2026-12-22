#include "frontend_scene.h"
#include "gsm_pending.h"
#include "script_state.h"
#include "../scgameremoval_fixture.h"

namespace scgameremoval {
using frontend32::Word;
using gsmadapter32::B;
using gsmadapter32::Field;
static void __stdcall Ask(const char* text,const char* label,U b,U c,U d,U e,U f,U g,U waiting,U pause) {
    Check(!b && !c && !d && !e && !f && !g);
    Prompt(text,label,waiting,pause);
}
static void __stdcall Hide(U value) { Toggle(value); }
static void __thiscall Summary(const stats32::Text* text) { Line(text->c_str()); }
static void __stdcall Notice(const stats32::Text* text) { Lost(text->c_str()); }
static void __cdecl Remove(U p,U reason) { Removed(Word(p+16),reason); }
static void __thiscall Send(gsmadapter32::Peer*,U message) { Packet(B(Word(message))); }

struct Original {
    script32::State vm;
    U methods[9]{};
    gsmadapter32::Peer peer;
    gsmadapter32::Adapter adapter;
    Original() {
        Word(0x18ca654)=P(vm.wrapper);
        Check(!vm.Run(script));
        frontend32::localize=Lookup;
        methods[4]=P(reinterpret_cast<void*>(Send));
        peer.vt=P(methods);
        peer.id=72;
        gsmadapter32::Adapter::SetPeer(peer.id,P(&peer));
    }
    ~Original() { Word(0x18ca654)=0; }
    void Step(Trial t) {
        U s=Call(0xc942f0);
        U data=s+24;
        Word(data+0x1a0)=3;
        B(data+0xd1)=t.Multi();
        B(data+0x1b4)=t.Final();
        B(data+0x25)=1+t.Human();
        Word(s+0x1d0)=31;
        B(s+0x298)=t.Active();
        Word(s+0x29c)=t.Match()?2:1;
        gsmplayer::Record leaving;
        for (U j=0;j<2;++j) {
            gsmgame::PlayerPair pair{j,{}};
            U p=P(&pair.data);
            Word(p+16)=t.Id(j);
            B(p+40)=Byte(j);
            B(p+42)=!j || t.Human();
            B(p+43)=j && t.Observer();
            B(p+46)=1;
            Call(0x405770,{0,p+64},{P(t.Name(j)),U(std::strlen(t.Name(j)))});
            U result[2]{};
            Check(Call(0xadd560,{data+24,0,0,0,P(result)},{P(&pair)})==P(result));
            if (t.Id(j)==t.Leaving()) {
                U q=P(&leaving);
                Word(q+16)=t.Id(j);
                B(q+40)=Byte(j);
                B(q+42)=!j || t.Human();
                B(q+43)=j && t.Observer();
                B(q+46)=1;
                Call(0x405770,{0,q+64},{P(t.Name(j)),U(std::strlen(t.Name(j)))});
            }
        }
        Field(0x28)=s;
        Field(12)=t.PhaseOne()?1:t.Match()?4:0;
        Word(0x18f409c)=0;
        Word(0x18f3d98)=t.Notice();
        B(0x18f77c4)=t.Summary();
        Check(Call(0xad4eb0,{0,s},{4,P(reinterpret_cast<void*>(Remove))})&255);
        auto dump=[&] {
            float left;
            std::memcpy(&left,&Word(s+0x2a0),4);
            Flags(B(s+0x2a4),left,B(data+0x1b4),B(data+0x1b6),
                  Word(0x18f409c),Word(data+32),B(data+0x25));
        };
        if (t.Countdown()) Call(0xc91920,{},{s});
        if (t.Pending()) Call(bvser32::Slot(s,16),{0,s},{t.Missing()?0:t.Target()});
        dump();
        U reason=t.Reason();
        bool ok=Call(bvser32::Slot(s,26),{0,s},{P(&leaving),P(&reason)})&255;
        Result(ok,reason);
        dump();
        Word(0x18f3d98)=Field(0x28)=0;
        B(0x18f77c4)=0;
        Call(bvser32::Slot(s,2),{0,s},{1});
        Check(!vm.Top());
    }
};
} // namespace scgameremoval

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    gsmadapter32::Prepare();
    HookJump(0xb81330,reinterpret_cast<void*>(scgameremoval::Ticks));
    HookJump(0xf21edc,reinterpret_cast<void*>(stats32::Format));
    HookJump(0xb27a70,reinterpret_cast<void*>(frontend32::Localized));
    HookJump(0xc88080,reinterpret_cast<void*>(scgameremoval::Ask));
    HookJump(0xc87f20,reinterpret_cast<void*>(scgameremoval::Hide));
    HookJump(0xbe4df0,reinterpret_cast<void*>(scgameremoval::Notice));
    HookJump(0xcab7e0,reinterpret_cast<void*>(scgameremoval::Summary));
    return scgameremoval::Run<scgameremoval::Original>(argc,argv);
}
