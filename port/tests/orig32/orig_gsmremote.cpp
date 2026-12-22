#include "gsm_game.h"
#include "session_storage.h"
#include "../gsmlaunchvectors_fixture.h"

namespace launchvectors {
using bvser32::Word;
struct Remote {
    U rows[4]{};
    Remote() { Call(0xadd080,{P(rows)}); }
    ~Remote() { Call(0xadd170,{P(rows)});Check(!rows[1] && !rows[2] && !rows[3]); }
    U Row(U n) const { return rows[1]+0xa4*n; }
    static void Runtime(U p) {
        // Only the low byte of each bool is owned by the record.
        Check((Word(p+8)&255)==1 && (Word(p+0x3c)&255)==1);
        auto& map=*reinterpret_cast<sti32::strings::RawMap*>(p+0x94);
        sti32::strings::Verify(map,{{"local","transient"}});
    }
    U Add(U pos,U player) {
        U result=0;
        Check(Call(0xade100,{0,0,0,0,0,P(rows)},{P(&result),Row(pos),player})==P(&result));
        Check(result==Row(pos));
        return result;
    }
    void Insert(Step s) {
        U player[41]{};
        {
            gsmgame::PlayerPair src{s.Seed()&255,{}};
            U pair[42]{};
            gsmplayer::Transfer(P(&src.data),s.Seed(),false);
            gsmplayer::Runtime(P(&src.data),false);
            Check(Call(0xae0f50,{P(&src),0,0,0,P(pair)})==P(pair));
            Check((pair[0]&255)==src.key && Word(P(pair)+4+0x98)!=Word(P(&src.data)+0x98));
            Call(s.Seed()&1?0xae2750:0xae3970,{0,P(pair)+4},{P(player)});
            Check(Word(P(player)+0x98)!=Word(P(pair)+4+0x98));
            Call(0xaee4b0,{P(pair)});
            Check(!(pair[1+0x54/4] || pair[1+0x70/4] || pair[1+0x8c/4]));
            Runtime(P(&src.data));
        }
        gsmplayer::Transfer(P(player),s.Seed(),true);
        Runtime(P(player));
        U value=Add(s.At(),s.Alias()?Row(s.From()):P(player));
        Check(rows[2]==Row(s.n+1));
        Call(0xa7c6f0,{},{P(player)});
        Runtime(value);
        std::printf(" %u.%u",(rows[3]-rows[1])/0xa4,Word(value+16));
    }
    void Read(U n,Step s) {
        U value=Row(n);
        gsmplayer::Transfer(value,s.Seed(),true);
        Runtime(value);
        std::printf(" %u",Word(value+16));
    }
    static void Limits() {
        Remote r;
        Check(Call(0xade170,{11,0,0,0,0,P(r.rows)})&255);
        for (U i=0;i<8;++i) {
            Call(0xa99820,{},{r.rows[2]});
            r.rows[2]+=0xa4;
        }
        for (U pos:{0,4,10,3}) {
            for (U i=0;r.Row(i)!=r.rows[2];++i) {
                Word(r.Row(i)+0xc)=0x7f800011u+i;
                Word(r.Row(i)+0x38)=0xff800123u+i;
            }
            r.Add(pos,r.Row(5));
            for (U p=r.rows[1];p!=r.rows[2];p+=0xa4) std::printf(" %08x.%08x",Word(p+0xc),Word(p+0x38));
            std::puts("");
        }
    }
};
} // namespace launchvectors

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    vector32::Cleanup(0xadfac0,{0xadfc7f,0xadfd75});
    storage32::Calls(0xadfc97,0xadfaa0);
    storage32::Calls(0xadfcb7,0xadfaa0);
    storage32::Calls(0xadfd89,0xadfaa0);
    storage32::Release(0xae1e70,0xae1eca,0xae1ed5,0xa7c6f0);
    storage32::Calls(0xaee4b5,0xa7c6f0);
    return launchvectors::Run<launchvectors::Remote>(argc,argv);
}
