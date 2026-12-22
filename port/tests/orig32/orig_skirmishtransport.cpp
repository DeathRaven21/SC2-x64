#include "frontend_scene.h"
#include "gsm_adapter.h"
#include "../skirmishtransport_fixture.h"

namespace skirmishtransport {
using frontend32::Word;
using frontend32::Byte;
using gsmadapter32::Field;
using stats32::Text;
constexpr U self=0x18f7000;
static void __thiscall SentMessage(U* peer,U message) {
    Sent(peer[1],reinterpret_cast<const void*>(Word(message)),Word(message+4)-Word(message));
}
static bool __thiscall LaunchMatch(void* owner) { Check(P(owner)==Word(0x18f60b4));return Start(); }
static void __stdcall SetLabel(U p,const Text* text,U a,U b) {
    Check(!a && !b);
    auto& label=*reinterpret_cast<Text*>(p+0x7c);
    stats32::Take(label);
    stats32::Init(label,text->c_str());
}
static void __fastcall Scroll(U p) { Label(reinterpret_cast<Text*>(p+0x7c)->c_str()); }
static void Prepare() {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    gsmadapter32::Prepare();
    frontend32::localize=Localize;
    HookJump(0xb1b3d0,reinterpret_cast<void*>(SetLabel));
    HookJump(0xb1c280,reinterpret_cast<void*>(Scroll));
    HookJump(0xad9bc0,reinterpret_cast<void*>(LaunchMatch));
}
struct Original {
    U methods[9]{},peers[3][2]{};
    gsmadapter32::Adapter adapter;
    frontend32::Scene scene;
    frontend32::Control label;
    Text& Caption() { return *reinterpret_cast<Text*>(label.Address()+0x7c); }
    Original() {
        Check(Call(0xc6d930)==self);
        gsmgame::Record game;
        gsmgame::PlayerPair pair{0,{}};
        U p=P(&pair.data),out[2]{};
        Word(p+16)=trial.Id();
        Byte(p+0x2a)=1;
        Call(0x405770,{0,p+0x40},{P(trial.Player()),U(std::strlen(trial.Player()))});
        Check(Call(0xadd560,{P(&game)+0x18,0,0,0,P(out)},{P(&pair)})==P(out));
        Field(0x28)=Word(0x18f60b4)=Call(0xad5420,{},{P(&game),trial.Id()});
        Field(0x10)=2;
        Field(12)=1;
        methods[4]=P(reinterpret_cast<void*>(SentMessage));
        for (U i=0;i<trial.Count();++i) {
            peers[i][0]=P(methods);
            peers[i][1]=trial.Id()+i+1;
            adapter.SetPeer(peers[i][1],P(peers[i]));
        }
        label.Init("label_chat_area");
        stats32::Init(Caption(),"");
        scene.Reset(true,true);
        if (trial.Label()) scene.Add(label);
        Word(self)=scene.Address();
    }
    ~Original() {
        stats32::Take(Caption());
        Call(0xc6db60);
        U manager=Word(0x18f60b4);
        Word(0x18f60b4)=Field(0x28)=0;
        Call(bvser32::Slot(manager,2),{0,manager},{1});
    }
    void Chat() {
        Text line{};
        stats32::Init(line,trial.Text());
        Call(0xc7c3b0,{},{P(&line)});
        stats32::Take(line);
    }
    void Change() {
        Text fields[2]{};
        stats32::Init(fields[0],trial.Option());
        stats32::Init(fields[1],trial.Value());
        U a[14];
        std::memcpy(a,fields,sizeof a);
        Call(0xc7c060,{},{self,a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7],a[8],a[9],a[10],a[11],a[12],a[13]});
    }
    void Launch() {
        Byte(self+0x5c)=1;
        Call(0xc706f0,{},{0});
        Check(!Byte(self+0x5c));
    }
};
} // namespace skirmishtransport
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    skirmishtransport::Prepare();
    return skirmishtransport::Run<skirmishtransport::Original>(argc,argv);
}
