#include "gsm_adapter.h"
#include "statvalues.h"
#include "../scgamestarts_fixture.h"

namespace scgamestarts {
using gsmadapter32::Field;
using gsmadapter32::B;
using bvser32::Word;
static U actor;
static long long __cdecl Clock() { return 1; }
static void Print() {
    std::printf(" game%u",U(B(actor+0x1cc)));
    U end=Word(actor+0x34),node=Word(end);
    while (node!=end) {
        Player(B(node+12),Word(node+0x20),B(node+0x45));
        Call(0xa7c7d0,{0,0,P(&node)});
    }
}
static bool __cdecl Publish() {
    std::printf(" publish");
    Print();
    return true;
}
static bool __cdecl Request() { Finalize(B(actor+0x1cc));return true; }
struct Original {
    gsmadapter32::Adapter link;
    explicit Original(Trial t) {
        actor=Call(0xc942f0);
        Check(actor && bvser32::Slot(actor,5)==0xc94480 && bvser32::Slot(actor,7)==0xc91b30);
        U game=actor+0x18;
        B(actor+0x298)=t.Active();
        Word(game+0x40)=11;
        Word(game+0x1a0)=3;
        B(game+0x80)=Byte(t.Spots());
        B(game+0x1b4)=t.Finalized();
        Call(0x405770,{0,game+0xe0},{P(t.Spawn()),U(std::strlen(t.Spawn()))});
        for (U j=0;j<t.Count();++j) {
            gsmgame::PlayerPair pair{t.Slot(j),{}};
            const U p=P(&pair.data);
            Word(p+16)=11+j;
            B(p+40)=t.Slot(j);
            B(p+42)=t.Human(j);
            B(p+43)=(j%3==2);
            B(p+53)=t.Start(j);
            U result[2]{};
            Check(Call(0xadd560,{game+24,0,0,0,P(result)},{P(&pair)})==P(result));
        }
        Field(0x28)=t.Attached()?actor:0;
    }
    ~Original() {
        Field(0x28)=0;
        Call(0xc943f0,{0,actor},{1});
    }
    void CanLaunch() {
        U reason=0;
        bool ok=(Call(0xc94480,{0,actor},{P(&reason)})&255)!=0;
        Report(ok,reinterpret_cast<const char*>(reason));
        if (reason) Call(0xefe003,{},{reason});
    }
    bool Launch() { return (Call(0xc91b30,{0,actor})&255)!=0; }
    void Dump() {
        std::printf(" active%u",U(B(actor+0x2a4)));
        Print();
    }
    static void Shuffle(std::vector<int>& values) {
        Call(0xc973a0,{},{P(values.data()),P(values.data()+values.size())});
    }
};
} // namespace scgamestarts

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    stats32::PrepareValues(true);
    gsmadapter32::Prepare();
    HookJump(0xb81330,reinterpret_cast<void*>(scgamestarts::Clock));
    HookJump(0xefff41,reinterpret_cast<void*>(scgamestarts::Draw));
    HookJump(0xaee4c0,reinterpret_cast<void*>(scgamestarts::Publish));
    HookJump(0xaec500,reinterpret_cast<void*>(scgamestarts::Request));
    return scgamestarts::Run<scgamestarts::Original>(argc,argv);
}
