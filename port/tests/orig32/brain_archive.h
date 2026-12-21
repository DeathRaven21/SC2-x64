#pragma once
#include "neural_links.h"
#include "../brainser_fixture.h"

namespace brain32archive {
using namespace bvser32;
using brainser::Require;
using brainser::Sample;
using platoon32archive::Byte;
using cmdlist32::Bind;
inline U type,armyType;
inline void Register() {
    netlinks32::Register();
    squad32::CheckHelper(0x18d56a4,0x62b570,0x637f00,0x62b4e0,0x631f50,0x62b510,0x62b540);
    squad32::CheckHelper(0x18d571c,0x62b600,0x62b620,0x62b640,0x632110,0x62b670,0x62b6a0);
    for (U f:{0x106cab0,0x106caf0,0xb661b0}) Call(f);
    type=Lookup(0x153fab0);
    armyType=Lookup(0x1558c08);
    Require(type && armyType);
}
inline void Finish() {
    Call(0x10a4f70);
    Call(0x10a4f40);
    netlinks32::Finish();
}
inline U Create(U helper=0x62b570) {
    U out[6]{};
    Call(helper,{0,0,0,0,P(out)},{0,0,0,P(out)});
    Require(out[0] && out[1]==type && out[4]==1);
    return out[0];
}
inline U Stage() {
    U p=Call(0xefe00e,{},{20});
    Call(0x408d00,{p});
    return p;
}
struct References {
    brainlists32::References refs;
    armyserde32::Army enemy;

    U Sim() { return P(&refs.refs.sim); }
    U Enemy(U army,const Sample& d) { return d.Enemy()==1 ? army:d.Enemy()==2 ? enemy.p:0; }
    template<class Archive> void BindRefs(Archive& a,U army,bool read) {
        refs.Bind(a,read);
        Bind(a,read,army,armyType);
        Bind(a,read,enemy.p,armyType);
        Bind(a,read,P(&refs.context.outside),rootplan32::result);
    }
    void Preload(U p,const Sample& d) {
        if (!d.Preload()) return;
        squad32::Text(p+0x5c,"keep");
        Word(p+0x3c)=brainperson32::Create();
        for (U j=0;j<6;++j) Word(p+0xdc+j*4)=Stage();
        netlinks32::Key("old").At(p+0x78)=0;
    }
    void Fill(U p,U army,const Sample& d) {
        Word(p+0x34)=d.Army()?army:0;
        Word(p+0x38)=Enemy(army,d);
        if (d.Profile()) {
            U profile=Word(p+0x3c)=brainperson32::Create();
            brainperson32::Fill(profile,Sim(),d.Personality());
        }
        squad32::Text(p+0x40,d.Plan());
        squad32::Text(p+0x5c,d.Victory());
        refs.Fill(p+0x84,p+0xc0,d.Lists());
        Word(p+0xcc)=d.Simulation()?Sim():0;
        for (U j=0;j<6;++j) if (d.Stage(j)) {
            U s=Word(p+0xdc+j*4)=Stage();
            if (d.Task(j)) {
                U t=rootplan32::Create();
                refs.context.Fill(t,*reinterpret_cast<rootplan32::Stage*>(s),0,Sim(),d.TaskSample(j));
                Byte(t+20)=1;
            }
            Byte(s+16)=d.Flag(j);
        }
        for (U k=0;k<d.Bits();++k) {
            U out[3]{};
            Call(0x404650,{0,0,0,0,d.Cat(k),P(out)},{p+0xa0});
        }
        for (U k=d.Size();k;--k) {
            U r[2]{};
            Call(Word(net32::net+0x48),{},{P(r)});
            auto q=netlinks32::Key(d.Key(k)).At(p+0x78)=r[0];
            neuralser::Sample data{d.i+11*k};
            neural::Network n;
            Call(0x411580,{data.i+0x7565,0,P(n.rng)});
            Call(0x667770,{0,0,0,0,0,q},{P(n.sim),0,0x74736554,0,0,0,4,15,
                                          data.Inputs(),data.Hidden(),data.Outputs()});
            n.p=q;
            n.Options(data.i&8,data.i&16);
            data.Train(n,false);
            n.p=P(n.data);
            Word(q+4)=Sim();
            Word(q+0x24)=data.Counter();
        }
    }
    void Verify(U p,U army,const Sample& d) {
        Require(p && Word(p+0x34)==(d.Army()?army:0) && Word(p+0x38)==Enemy(army,d));
        Require(bool(Word(p+0x3c))==d.Profile());
        if (d.Profile()) brainperson32::Verify(Word(p+0x3c),Sim(),d.Personality());
        Require(squad32::Text(p+0x40)==d.Plan() && squad32::Text(p+0x5c)==d.LoadedVictory());
        refs.Verify(p+0x84,p+0xc0,d.Lists());
        Require(Word(p+0xcc)==(d.Simulation()?Sim():0));
        for (U j=0;j<6;++j) {
            U s=Word(p+0xdc+j*4);
            Require(bool(s)==d.Stage(j));
            if (!s) continue;
            Require(Byte(s+16)==d.Flag(j));
            if (!d.Task(j)) { Require(Word(s)==s && Word(s+8)==s+8); continue; }
            auto r=d.TaskSample(j);
            U head=s+(r.Waiting()?8:0),thread=Word(head);
            Require(thread!=head && Word(thread)==head);
            refs.context.Verify(Word(thread+16),*reinterpret_cast<rootplan32::Stage*>(s),0,Sim(),r,true);
        }
        for (U k=0;k<d.Bits();++k) Require(Call(0x4045a0,{0,d.Cat(k),p+0xa0})&1);
        Require(!Word(p+0xd0) && !Word(p+0xd4) && !Word(p+0xd8));
        for (U k=1;k<=d.Size();++k) {
            U q=netlinks32::Key(d.Key(k)).At(p+0x78);
            Require(q && Word(q+0x24)==neuralser::Sample{d.i+11*k}.Counter());
            net32::DumpRestored(q);
        }
        Require(Word(p+0x80)==d.Size()+U(d.Preload() && d.Version()>=2));
    }
};
} // namespace brain32archive