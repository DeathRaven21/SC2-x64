#include "gsm_game.h"
#include "../gsmroster_fixture.h"
#include <windows.h>
namespace roster {
using bvser32::Word;
struct Original {
    Original() {
        bvser32::Redirect();
        SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    }
    bool Changed(U a,U b) {
        return Call(0xadc1b0,{0,0,0,0,a,b})&255;
    }
    void Test(Trial t) {
        gsmgame::Record game;
        auto p=P(&game);
        *reinterpret_cast<Byte*>(p+0x24)=t.Limit();
        for (U j=0;j<t.Count();++j) {
            gsmgame::PlayerPair pair{t.Slot(j),{}};
            U value=P(&pair.data);
            Word(value+0x10)=t.Id(j);
            Word(value+0x24)=U(t.Team(j));
            *reinterpret_cast<Byte*>(value+0x28)=t.Slot(j);
            *reinterpret_cast<Byte*>(value+0x2b)=Byte(t.Observer(j));
            U result[2]{};
            Check(Call(0xadd560,{p+0x18,0,0,0,P(result)},{P(&pair)})==P(result));
        }
        U s=Call(0xad5420,{},{p,t.Id(0)});
        Check(s);
        U head=Word(p+0x1c),node=head;
        for (U j=0;j<t.Count();++j) {
            if (j%3==0) Call(0xae0cf0,{0,0,P(&node)});
            else Check(Call(j%3==1?0xaded10:0xae0640,{0,0,0,0,P(&node)})==P(&node));
            Check(node!=head);
            std::printf("r%u.%u ",Word(node+12)&255,Word(node+0x20));
        }
        Check(node==Word(head));
        Byte free=0xb5;
        U has=Call(0xad88e0,{0,s},{P(&free)})&255;
        U players=Call(0xadc080,{s})&255;
        U teams=Call(0xadc0c0,{0,s})&255;
        std::printf("%u %u %u %u",players,teams,has,U(free));
        for (U j=0;j<12;++j) {
            U it=0;
            Check(Call(0xad4e60,{s},{P(&it),t.Query(j)})==P(&it));
            std::printf(" %u",it==Word(s+0x34)?~U{}:Word(it+0x20));
        }
        gsmplayer::Record a;
        gsmplayer::Transfer(P(&a),t.i,false);
        gsmplayer::Record b(a);
        Difference(t.i,[&](U off,auto value,auto) {
            if constexpr (std::is_same_v<decltype(value),std::string>)
                Call(0x405770,{0,P(&b)+off},{P(value.data()),U(value.size())});
            else std::memcpy(reinterpret_cast<Byte*>(&b)+off,&value,sizeof(value));
        });
        Check(!Changed(P(&a),P(&a)));
        std::printf(" %u %u",U(Changed(P(&a),P(&b))),U(Changed(P(&b),P(&a))));
        Call(bvser32::Slot(s,2),{0,s},{1});
    }
};
} // namespace roster
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return roster::Run<roster::Original>(argc,argv);
}
