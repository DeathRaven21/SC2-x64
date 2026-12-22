#include "gsm_game.h"
#include "../gsmpeers_fixture.h"
#include <windows.h>

namespace gsmpeertest {
using bvser32::Word;
constexpr U link=0x18f2060;
static Byte& B(U at) { return *reinterpret_cast<Byte*>(at); }
static void __cdecl Log(const char*,...) {}
static void __cdecl Changed() { std::printf(" changed"); }
static void __cdecl Removed(U p,U reason) { std::printf(" removed%u.%u",Word(p+16),reason); }
static void __thiscall Send(void* peer,U m) {
    Sent(Word(P(peer)+4),reinterpret_cast<void*>(Word(m)),Word(m+4)-Word(m));
}
static void __thiscall Disconnect(void* peer) { std::printf(" disconnect%u",Word(P(peer)+4)); }
static void __thiscall Provider(void* player,U) { std::printf(" remove%u",Word(P(player)+16)); }
static void __thiscall Voice(void*,U id) { std::printf(" voice%u",id); }
static void __thiscall Publish(void* g,U) { std::printf(" publish%u",Word(P(g)+32)); }

struct Original {
    Trial t;
    gsmgame::Record game;
    gsmplayer::Record player;
    U s,peers[3][2]{},nil[6]{},methods[8]{};
    U MakeNode(U j,U parent) {
        U node=Call(0xefe00e,{},{24});
        Word(node)=Word(node+8)=P(nil);
        Word(node+4)=parent;
        Word(node+12)=11+j;
        Word(node+16)=P(peers[j]);
        Word(node+20)=1;
        peers[j][0]=P(methods);
        peers[j][1]=11+j;
        return node;
    }
    explicit Original(Trial input):t(input) {
        U g=P(&game);
        Word(g)=12345;
        Word(g+20)=t.i;
        B(g+37)=3;
        for (U i=0;i<3;++i) {
            gsmgame::PlayerPair pair{i,{}};
            auto value=P(&pair.data);
            Word(value+16)=11+i;
            B(value+40)=Byte(i);
            B(value+42)=1;
            U result[2]{};
            Check(Call(0xadd560,{g+0x18,0,0,0,P(result)},{P(&pair)})==P(result));
        }
        U p=P(&player);
        Word(p+16)=t.Target();
        B(p+40)=Byte(t.Target()-11);
        Word(p+36)=125;
        methods[4]=P(reinterpret_cast<void*>(Send));
        methods[7]=P(reinterpret_cast<void*>(Disconnect));
        // Perfect one- and three-node trees with all black nodes. Storage
        // belongs to the original allocator so its own erase can free it.
        nil[0]=nil[1]=nil[2]=P(nil);
        nil[5]=257;
        if (t.Count()==1) nil[0]=nil[1]=nil[2]=MakeNode(0,P(nil));
        else if (t.Count()==3) {
            nil[1]=MakeNode(1,P(nil));
            nil[0]=Word(nil[1])=MakeNode(0,nil[1]);
            nil[2]=Word(nil[1]+8)=MakeNode(2,nil[1]);
        }
        Word(link+0x4c)=P(nil);
        Word(link+0x50)=t.Count();
        Word(link+0x88)=t.Host();
        Word(link+0x10)=t.Mode();
        Word(link+0x28)=s=Call(0xad5420,{},{g,11});
        Check(s);
        Check(Call(0xad4eb0,{0,s},{7,P(reinterpret_cast<void*>(Changed))})&255);
        Check(Call(0xad4eb0,{0,s},{4,P(reinterpret_cast<void*>(Removed))})&255);
    }
    ~Original() {
        Word(link+0x28)=0;
        Call(bvser32::Slot(s,2),{0,s},{1});
        while (nil[0]!=P(nil)) {
            U out=0;
            Call(0xaf1570,{},{link+0x48,P(&out),nil[0]});
        }
        Check(Word(link+0x50)==0);
        Word(link+0x4c)=0;
    }
    bool Step(U n) {
        switch (n) {
        case 0:return Call(0xaeb5f0,{},{P(&player)})&255;
        case 1:return Call(0xaeb9f0,{},{P(&player),t.Source()})&255;
        case 2:return Call(0xaebb60,{},{P(&game),t.Source()})&255;
        case 3:return Call(0xaee4c0,{0,0,0,0,link,P(&game)})&255;
        case 5:return Call(0xaeb8b0,{},{P(&player)})&255;
        default:return Call(0xaeb360,{0,link},{P(&player),t.Reason()})&255;
        }
    }
    void Show() { std::printf(" %u.%u.%u",Word(s+0x38),B(s+0x3d),Word(link+0x50)); }
};
} // namespace gsmpeertest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(gsmpeertest::Log));
    HookJump(0xb02a70,reinterpret_cast<void*>(gsmpeertest::Provider));
    HookJump(0xa9af20,reinterpret_cast<void*>(gsmpeertest::Voice));
    HookJump(0xb019b0,reinterpret_cast<void*>(gsmpeertest::Publish));
    return gsmpeertest::Run<gsmpeertest::Original>(argc,argv);
}
