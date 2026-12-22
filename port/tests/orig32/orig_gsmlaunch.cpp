#include "gsm_game.h"
#include "gsm_peers.h"
#include "../gsmlaunch_fixture.h"
#include <windows.h>
#include <set>

namespace gsmlaunch {
using bvser32::Word;
static Byte& B(U at) { return *reinterpret_cast<Byte*>(at); }
static U actor;
static bool outcome;
static void __cdecl Log(const char*,...) {}
static bool __thiscall Start(void* current) {
    Check(P(current)==actor);
    std::printf(" start%u",Word(0x18f206c));
    return outcome;
}
static void __thiscall Send(void* self,U msg) {
    Sent(Word(P(self)+4),reinterpret_cast<const Byte*>(Word(msg)),Word(msg+4)-Word(msg));
}
static bool __stdcall Provider(U p) {
    Check(p==1);
    std::printf(" provider");
    return true;
}

using gsmpeers::Tree;
struct Original {
    Trial t;
    Tree links{true},sets[6],recipients;
    U vtable[5]{},peers[6][2]{};
    explicit Original(Trial input):t(input) {
        gsmgame::Record g;
        Word(P(&g)+0x40)=t.Owner();
        for (U n=0;n<t.Count();++n) {
            gsmgame::PlayerPair pair{n,{}};
            U p=P(&pair.data);
            Word(p+16)=t.Id(n);
            B(p+42)=t.Human(n);
            B(p+43)=t.Observer(n);
            B(p+45)=t.Ready(n);
            B(p+46)=t.Finalized(n);
            auto name=t.Name(n);
            Call(0x405770,{0,p+64},{P(name.c_str()),U(name.size())});
            U result[2]{};
            Check(Call(0xadd560,{P(&g)+0x18,0,0,0,P(result)},{P(&pair)})==P(result));
            if (t.Row(n)) {
                auto& row=links.Add(t.Id(n));
                row.head=P(&sets[n].nil);
                std::set<U> keys;
                for (U m=0;m<t.Count();++m)
                    if (t.Connected(n,m)) keys.insert(t.Id(m));
                for (U id:keys) sets[n].Add(id);
                row.count=sets[n].used;
            }
        }
        actor=t.Active()?Call(0xad5420,{},{P(&g),29}):Call(0xad53c0);
        Check(actor);
        outcome=t.Result();
        Word(0x18f2088)=t.Attached()?actor:0;
        Word(0x18f20b8)=P(&links.nil);
        Word(0x18f20bc)=links.used;
        vtable[4]=P(reinterpret_cast<void*>(Send));
        for (U n=0;n<t.Sends();++n) {
            peers[n][0]=P(vtable);
            peers[n][1]=n;
            recipients.Add(t.Id(n)).value=P(peers[n]);
        }
        Word(0x18f20ac)=P(&recipients.nil);
        Word(0x18f20b0)=recipients.used;
        Word(0x18f206c)=0;
        Word(0x18f2070)=t.Mode();
        Word(0x18f207c)=t.Provider();
    }
    ~Original() {
        for (U p:{0x18f2088,0x18f20b8,0x18f20bc,0x18f20ac,0x18f20b0,0x18f207c}) Word(p)=0;
        Call(bvser32::Slot(actor,2),{0,actor},{1});
    }
    void Run() {
        U text=0;
        auto report=[&](U r) {
            Report(bool(r&255),reinterpret_cast<const char*>(text));
            if (text) Call(0xefe003,{},{text});
            text=0;
        };
        report(Call(0xaebce0,{},{P(&text)}));
        report(Call(0xaebf10,{0,0,0,0,0,P(&text)}));
        report(Call(0xaec080,{0,0,0,0,0,P(&text)}));
        report(Call(0xaec1f0,{0,P(&text)}));
        report(Call(0xad6bf0,{0,actor},{P(&text)}));
        U ok=t.Plain()?Call(0xad6c50,{0,actor}):Call(0xad6c60,{0,actor},{t.Force()});
        std::printf(" returned%u.%u",ok&255,Word(0x18f206c));
    }
};
} // namespace gsmlaunch
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(gsmlaunch::Log));
    HookJump(0xad9bc0,reinterpret_cast<void*>(gsmlaunch::Start));
    HookJump(0xb004e0,reinterpret_cast<void*>(gsmlaunch::Provider));
    return gsmlaunch::Run<gsmlaunch::Original>(argc,argv);
}
