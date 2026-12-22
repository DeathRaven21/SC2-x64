#include "vfs.h"
#include "gsm_game.h"
#include "gsm_peers.h"
#include "script_state.h"
#include "client32.h"
#include "../gsmsession_fixture.h"

namespace gsmsession {
using bvser32::Word;
static Byte& B(U p) { return clients::Byte(p); }
using clients::String;
static U current;
static void __cdecl Log(const char*,...) {}
static void __cdecl Started() {
    Check(Word(0x18f069c)!=0);
    std::printf(" event%d",int(Word(current+0x29c)));
}
static void Assign(U p,const std::string& s) {
    Call(0x405770,{0,p},{P(s.c_str()),U(s.size())});
}
static void ReadLaunch(U launch,U s) {
    Check(Word(launch+0x2c)==s);
    U info=Word(launch+0x1c);
    Launch(B(launch+0x24),B(launch+0x25),B(launch+0x26),Word(launch+0x30),
           String(launch),int(Word(info+0x68)),B(info+0x88),Word(info+0xb0));
    for (U p=Word(info+0x58);p<Word(info+0x5c);p+=36)
        std::printf(" s%u.%u[%s]",Word(p),Word(p+32),String(p+4));
    for (U a=Word(info+0x48);a<Word(info+0x4c);a+=32) {
        std::printf(" a%u",Call(0x4012e0,{},{a}));
        auto next=[&](U pos){ return Call(0x401460,{pos,0,0,0,0,a}); };
        for (U pos=next(~0u),left=Call(0x4012e0,{},{a});left;--left,pos=next(pos)) std::printf(".%u",pos);
    }
    U m=Word(launch+0x28),n=Call(0x5db790,{0,m});
    std::printf(" n%u",n);
    for (U i=0;i<n;++i) {
        auto p=Call(0x5db7a0,{0,m},{i});
        if (p) std::printf(" c%u.%u.%u[%s]",Word(p+0x20),Word(p+0x24),Word(p+0x50),String(p+4));
        else std::printf(" -");
    }
    int count=int((Word(info+0x4c)-Word(info+0x48))/32);
    for (int i=-1;i<=count;++i) {
        std::printf(" r");
        for (int j=0;j<5;++j) std::printf(".%u",Call(0xad8520,{0,U(i),s}));
    }
    auto bytes=[](U p){ Bytes(std::string(String(p),Word(p+20))); };
    bytes(info+0x28);
    bytes(info+0xc);
    for (U p=Word(info+0xa4);p<Word(info+0xa8);p+=28) bytes(p);
}
// The original dispatcher registers ranges on the embedded receiver links.
// Disconnected peers live until their dispatchers have released those links.
constexpr U link=0x18f2060;
struct Peer {
    U object[259]{},id=0;
    U methods[9]{0,0,P((void*)Delay),P((void*)Delay),P((void*)Send),0,0,P((void*)Disconnect),0};
    static float __thiscall Delay(U) { return 0; }
    static void __thiscall Send(U c,U m) {
        std::printf(" send%u.%u",Word(c+259*4),Word(m+4)-Word(m));
    }
    static void __thiscall Disconnect(U c) { std::printf(" disconnect%u",Word(c+259*4)); }
    void Start(U who) {
        id=who;
        object[0]=P(methods);
        Call(0x4a4220,{0,0,P(object+1)});
        U pair[]={id,P(object)},out[2]{};
        Check(Call(0xaf14b0,{link+0x48},{P(out),P(pair)})==P(out) && (out[1]&255));
        Call(0x4a4330,{P(object+1)},{110,120,link});
        Call(0x4a4330,{P(object+1)},{130,200,link});
    }
    ~Peer() { if (id) Call(0x4a4260,{0,0,0,0,P(object+1)}); }
};
struct Original {
    vfs32::Vfs files{{},"."};
    script32::State vm;
    gsmpeers::Tree tree;
    explicit Original(const char* dir) {
        for (auto prefix:{"/lua","/maps/test","/maps/longname","/maps/incomplete","/maps/tiny","/maps/other","/maps/eight"})
            files.Add(dir,prefix,true);
        Word(0x18ca654)=P(vm.wrapper);
        Word(link+4)=Word(link+8)=link+4;
        tree.nil.head=257;
        Word(0x18f20ac)=P(&tree.nil);
        Check(!vm.Run(init));
    }
    ~Original() {
        Word(0x18ca654)=Word(0x18f20ac)=0;
    }
    void Step(Trial t) {
        gsmgame::Record game;
        U g=P(&game);
        Word(g+20)=t.Flags();
        Assign(g+0x48,t.Map());
        Assign(g+0x64,"/maps/unrelated");
        Word(g+0xbc)=t.Seed();
        B(g+0xd0)=t.Opt();
        B(g+0xd1)=t.Ranked();
        Word(g+0xd4)=U(t.Owner());
        Word(g+0xd8)=U(-22);
        B(g+0xdc)=1;
        B(g+0xdd)=t.Campaign();
        for (U j=0;j<t.Count();++j) {
            gsmgame::PlayerPair pair{j,{}};
            U p=P(&pair.data);
            Word(p+0x10)=t.Id(j);
            Word(p+0x18)=9;
            B(p+0x28)=j;
            B(p+0x29)=t.Faction(j);
            B(p+0x2a)=j<t.Humans();
            B(p+0x2b)=t.Observer(j);
            Assign(p+0x40,t.Name(j));
            U result[2]{};
            Check(Call(0xadd560,{g+0x18,0,0,0,P(result)},{P(&pair)})==P(result));
        }
        Peer peers[9];
        auto ids=t.Peers();
        Check(Word(link+4)==link+4 && Word(link+8)==link+4);
        for (U i=0;i<ids.size();++i) peers[i].Start(ids[i]);
        U s=current=Call(0xad5420,{},{g,t.Local()});
        Check(s && (Call(0xad4eb0,{0,s},{9,P(reinterpret_cast<void*>(Started))})&255));
        auto ok=(t.ViaLaunch()?Call(0xad6c60,{0,s},{1}):Call(0xad9bc0,{0,s}))&255;
        U launch=Word(0x18f069c);
        Check(t.ViaLaunch()?ok:(ok==bool(launch)));
        Check(!Word(link+0x50));
        for (U i=0;i<ids.size();++i) {
            auto* slots=peers[i].object+3;
            std::printf(" w%u.%u.%u",ids[i],slots[110]==link,slots[130]==link);
        }
        std::printf(" =%u.%d.%u",ok,int(Word(s+0x29c)),Word(0x18ca630));
        U out=s+24;
        std::printf(" speed%d.%u",int(Word(out+0xd8)),B(out+0xdc));
        U end=Word(out+0x1c),it=Word(end);
        while (it!=end) {
            U p=it+16;
            Player(B(it+12),Word(p+16),int(Word(p+20)),int(Word(p+24)),int(Word(p+36)),
                   B(p+41),B(p+42),B(p+43),Word(p+48),String(p+64),String(p+92));
            Call(0xa7c7d0,{0,0,P(&it)});
        }
        if (launch) {
            ReadLaunch(launch,s);
            Word(launch+0x2c)=0;
            Call(0xa75020,{0x18f069c});
            Word(0x18f069c)=Word(0x18ca630)=0;
        }
        Call(bvser32::Slot(s,2),{0,s},{1});
        Check(!vm.Top());
    }
};
} // namespace gsmsession

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    vfs32::Prepare(nullptr);
    bvser32::Redirect();
    clients::Init();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(gsmsession::Log));
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    int result=gsmsession::Run<gsmsession::Original>(argc,argv);
    disk32::Finish();
    return result;
}
