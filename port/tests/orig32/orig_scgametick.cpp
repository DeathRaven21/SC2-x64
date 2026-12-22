#include "frontend_scene.h"
#include "gsm_game.h"
#include "gsm_peers.h"
#include "script_state.h"
#include "../scgametick_fixture.h"

namespace scgametick {
using frontend32::Word;
static auto& B(U p) { return frontend32::Byte(p); }
static float F(U p) { float f;std::memcpy(&f,reinterpret_cast<void*>(p),4);return f; }
static void __cdecl Log(const char*,...) {}
static void __stdcall Prompt(const char* text,U a,U b,U c,U d,U e,U f,U g,U waiting,U pause) {
    Check(!a && !b && !c && !d && !e && !f && !g);
    Show(text,waiting,pause);
    B(0x18cae00)=visible;
}
static void __stdcall Hide(U value) {
    Toggle(value);
    B(0x18cae00)=visible;
}
static void __stdcall Notify(const stats32::Text* text) { Notice(text->c_str()); }
static void __thiscall Receive(U self,U type,U name,std::int64_t id) {
    Check(self==0x18f41b0);
    Challenge(type,name?reinterpret_cast<const char*>(name):"",id);
    if (name) Call(0xefe003,{},{name});
}
static void __thiscall Send(U,U message) {
    std::printf(" sent%u",U(B(Word(message))));
}
static U __cdecl Publish() { std::printf(" publish");return 1; }
static U __thiscall Start(U) { std::printf(" start");return 1; }

struct Original {
    script32::State vm;
    Original() {
        Word(0x18ca654)=P(vm.wrapper);
        Check(!vm.Run(setup));
        frontend32::localize=Label;
    }
    ~Original() { Word(0x18ca654)=0; }
    void Step(Trial t) {
        U frame[0x500/4]{};
        Word(0x18ca63c)=t.World()?P(frame):0;
        Word(P(frame)+0x4b8)=t.Local();
        Word(0x18f3d98)=t.Inbox();
        B(0x18cae00)=visible;
        U s=Call(0xc942f0);
        U game=s+24;
        Word(game+0x40)=t.Owner();
        B(game+0xd1)=t.Auto();
        B(game+0x19c)=t.Auto();
        Word(game+0x1a0)=t.Fast()?3:2;
        B(game+0x1b4)=t.Pending();
        B(game+0x24)=Byte(t.Count()+!t.Full());
        B(game+0x80)=Byte(t.Count());
        for (U i=0;i<t.Count();++i) {
            gsmgame::PlayerPair pair{i,{}};
            U p=P(&pair.data);
            Word(p+16)=t.Id(i);
            B(p+42)=1;
            B(p+45)=t.Ready();
            B(p+46)=t.Done();
            Word(p+48)=t.Source(i);
            Call(0x405770,{0,p+64},{P(t.Name(i)),U(std::strlen(t.Name(i)))});
            Word(p)=U(t.Account(i));
            Word(p+4)=U(t.Account(i)>>32);
            U result[2]{};
            Check(Call(0xadd560,{game+24,0,0,0,P(result)},{P(&pair)})==P(result));
        }
        Word(s+0x1d0)=t.Owner();
        B(s+0x298)=t.Host();
        Word(s+0x29c)=t.Lobby();
        gsmpeers::Tree links{true},row,recipients;
        if (t.Extra() && !t.MissingRow()) {
            auto& entry=links.Add(t.Id(1));
            entry.head=P(&row.nil);
            if (!t.MissingLink()) row.Add(t.Id(0));
            entry.count=row.used;
        }
        U vt[5]{0,0,0,0,P(reinterpret_cast<void*>(Send))},peer[]{P(vt),0};
        recipients.Add(t.Id(0)).value=P(peer);
        Word(0x18f2088)=t.Attached()?s:0;
        Word(0x18f20b8)=P(&links.nil);
        Word(0x18f20bc)=links.used;
        Word(0x18f20ac)=P(&recipients.nil);
        Word(0x18f20b0)=recipients.used;
        Word(0x18f206c)=Word(0x18f2070)=Word(0x18f207c)=0;
        if (t.Begin()) Call(0xc91920,{},{s});
        for (unsigned j=0;j<4;++j) {
            U r=P(frame)+0x494;
            Word(r)=t.Step(j);
            Word(r+4)=t.Source(0);
            Word(r+8)=t.i+j;
            Word(r+12)=t.Target();
            if (t.World()) {
                if (Word(r)==4) Call(bvser32::Slot(s,28),{0,s},{r});
                if (Word(r)==6 || Word(r)==7) Call(bvser32::Slot(s,29),{0,s},{r});
            }
            Call(bvser32::Slot(s,12),{0,s},{Bits(t.Seconds(j))});
            Dump(B(s+0x2a4),F(s+0x2a0),B(game+0x1b4),F(s+0x2a8),Word(game+0xc0),Word(0x18f206c));
        }
        for (U p:{0x18f2088,0x18f20b8,0x18f20bc,0x18f20ac,0x18f20b0,0x18f3d98,0x18ca63c}) Word(p)=0;
        Call(bvser32::Slot(s,2),{0,s},{1});
        Check(!vm.Top());
    }
};
} // namespace scgametick
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xb81330,reinterpret_cast<void*>(scgametick::Ticks));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(scgametick::Log));
    HookJump(0xf21edc,reinterpret_cast<void*>(stats32::Format));
    HookJump(0xb27a70,reinterpret_cast<void*>(frontend32::Localized));
    HookJump(0xc88080,reinterpret_cast<void*>(scgametick::Prompt));
    HookJump(0xc87f20,reinterpret_cast<void*>(scgametick::Hide));
    HookJump(0xbe4df0,reinterpret_cast<void*>(scgametick::Notify));
    HookJump(0xbebe10,reinterpret_cast<void*>(scgametick::Receive));
    HookJump(0xaee4c0,reinterpret_cast<void*>(scgametick::Publish));
    HookJump(0xc91da0,reinterpret_cast<void*>(scgametick::Start));
    return scgametick::Run<scgametick::Original>(argc,argv);
}
