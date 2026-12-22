#include "gsm_adapter.h"
#include "statvalues.h"
#include "../gsmdefaults_fixture.h"

namespace gsmdefaults {
using gsmadapter32::Field;
using gsmadapter32::link;
using gsmadapter32::B;
using bvser32::Word;
static void Text(U actor,const std::string& s,bool throughLink) {
    stats32::Text value{};
    value.capacity=15;
    Call(0x405770,{0,P(&value)},{P(s.data()),U(s.size())});
    U w[7]{};
    static_assert(sizeof(w)==sizeof(value));
    std::memcpy(w,&value,sizeof(w));
    // The PC function destroys this by-value string.
    if (throughLink)
        Call(0xaf0720,{0,0,0,0,link},{w[0],w[1],w[2],w[3],w[4],w[5],w[6]});
    else
        Call(0xadc260,{},{actor,w[0],w[1],w[2],w[3],w[4],w[5],w[6]});
}
struct Original {
    gsmadapter32::Adapter adapter;
    void Test(Trial t) {
        auto s=t.Text();
        gsmgame::Record game;
        {
            gsmplayer::Record source;
            U p=P(&source);
            Word(p+0x10)=t.Player();
            B(p+0x28)=t.Slot();
            Call(0x405770,{0,p+0x40},{P(s.data()),U(s.size())});
            U key=t.Slot(),pair[42]{},it=0;
            Check(Call(0xadcdd0,{P(&key),0,0,0,P(pair)},{p})==P(pair));
            Check(Call(0xadc7d0,{P(pair),0,0,0,0,P(&it)},{P(&game)+0x18})==P(&it));
            Check(B(it+12)==key && Word(it+0x20)==t.Player());
            Call(0xad5600,{P(pair)});
        }
        U actor=Call(0xad5420,{},{P(&game),t.Player()});
        Check(actor);
        Field(0x28)=t.Attached()?actor:0;
        Check(bvser32::Slot(actor,3)==0xad5490 && bvser32::Slot(actor,27)==0xadb3a0);
        Check(bvser32::Slot(actor,28)==0xad69c0 && bvser32::Slot(actor,29)==0xad69d0);
        U result=Call(0xad5490,{~0u,actor});
        Call(0xadb3a0,{0,actor});
        U start[]{4,t.Player(),t.Slot(),~t.Player()};
        U end[]{6,~t.Player(),t.Slot(),t.Player()};
        Call(0xad69c0,{0,actor},{P(start)});
        Call(0xad69d0,{0,actor},{P(end)});
        Text(actor,s,false);
        Text(actor,s,true);
        U p=Call(0xad81d0,{0,0,0,0,0,actor});
        Check(s==t.Text() && gsmgame::Text(p+0x40)==s);
        Show(result,Word(p+0x10),B(p+0x28),Word(actor+0x29c),
             B(actor+0x298),Field(0x28)==actor,U(s.size()));
        Field(0x28)=0;
        Call(bvser32::Slot(actor,2),{0,actor},{1});
    }
};
} // namespace gsmdefaults
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    gsmadapter32::Prepare();
    return gsmdefaults::Run<gsmdefaults::Original>(argc,argv);
}
