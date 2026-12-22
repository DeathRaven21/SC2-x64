#include "gsm_adapter.h"
#include "steam_profile.h"
#include "../steammatchstats_fixture.h"

namespace steammatchstats {
using bvser32::Word;
using gsmadapter32::B;
using gsmadapter32::Field;
static U callbacks[11]{},localStats=P(callbacks);
static U __cdecl Stats() { return P(&localStats); }
static bool __thiscall ReadFloat(U,const char*,float*) { return true; }
static bool __thiscall PutInt(U,const char*,int) { ++writes;return true; }
static bool __thiscall PutFloat(U,const char*,float) { ++writes;return true; }
static bool __thiscall Average(U,const char*,float,double) { ++writes;return true; }
static bool __thiscall Store(U) { ++stores;return true; }
static void Prepare() {
    SetImport(0x10c5b14,(void*)Stats);
    callbacks[1]=profile32::Func(ReadFloat);
    callbacks[3]=profile32::Func(PutFloat);
    callbacks[4]=profile32::Func(PutInt);
    callbacks[5]=profile32::Func(Average);
    callbacks[10]=profile32::Func(Store);
}
struct Original {
    gsmadapter32::Adapter adapter;
    gsmgame::Record game;
    U actor=0,previous=Field(0x1c);
    U provider[0x670/4]{},profile[20]{},stats[181][7]{};
    explicit Original(Trial t) {
        Field(0x1c)=P(provider);
        B(0x18f2340)=t.Enabled();
        for (U k=0;k<181;++k) {
            U p=0x15206d8+k*28;
            for (U field=0;field<3;++field) stats[k][field]=Word(p+4*field);
        }
        Word(P(provider)+0x654)=t.Owner()?P(profile):0;
        profile[4]=P(stats);
        profile[5]=181;
        B(P(profile)+0x18)=t.Ready();
        t.Seed([&](U k,int value){stats[k][3]=value;});
        U g=P(&game);
        Word(g+0x40)=t.Id(0);
        B(g+0xdd)=t.Campaign();
        B(g+0xd1)=t.Network();
        B(g+0x1a5)=t.Ranked();
        B(g+0x1b6)=t.Disconnect();
        Word(g+0xc0)=t.Rounds();
        Call(0x405770,{0,g+0xa0},{P(t.Victory()),U(std::strlen(t.Victory()))});
        for (U j=0;j<t.Players();++j) {
            gsmgame::PlayerPair pair{j,{}};
            U p=P(&pair.data);
            Word(p+0x0c)=Bits(t.Rating(j));
            Word(p+0x10)=t.Id(j);
            Word(p+0x14)=j;
            Word(p+0x24)=U(t.Team(j));
            B(p+0x28)=j;
            B(p+0x29)=t.Faction(j);
            B(p+0x2a)=t.Human(j);
            B(p+0x2b)=t.Observer(j);
            U out[2]{};
            Check(Call(0xadd560,{g+24,0,0,0,P(out)},{P(&pair)})==P(out));
        }
        actor=Call(0xad5420,{},{g,t.Id(t.Local())});
        Check(actor);
        Field(0x28)=actor;
    }
    ~Original() {
        Field(0x28)=0;
        Field(0x1c)=previous;
        Call(bvser32::Slot(actor,2),{0,actor},{1});
    }
    void Sync(Trial t,U pass) {
        U s[0x68/4]{};
        for (U k=0;k<20;++k) s[2+k]=Bits(t.Sample(k,pass));
        Word(P(s)+0x58)=t.Id(t.Local());
        B(P(s)+0x5c)=t.Won(pass);
        Call(0xb04fb0,{0,0,0,0,P(provider),P(&game)},{P(s)});
        std::printf(" S%u",pass==1?t.Won(pass):B(P(s)+0x5c));
    }
    void ReportRating(U state) {
        U r[5]{Bits(1.5f),Bits(2),Bits(3),Bits(4),1};
        provider[1]=state;
        bool ok=Call(0xb05130,{0,0,0,0,P(provider),P(r)})&255;
        Report(ok,r[0],r[1],r[2],r[3],B(P(r)+16),B(P(r)+17));
    }
    void Dump() {
        U k=0;
        for (auto& e:stats) Entry(k++,e[3],e[4],e[5],e[6]);
    }
};
} // namespace steammatchstats
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    gsmadapter32::Prepare();
    steammatchstats::Prepare();
    return steammatchstats::Run<steammatchstats::Original>(argc,argv);
}
