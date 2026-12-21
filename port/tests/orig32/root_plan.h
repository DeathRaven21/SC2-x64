#pragma once
#include "squad_archive.h"
#include "command_list.h"
#include "../rootplan_fixture.h"

namespace rootplan32 {
using namespace bvser32;
using rootplan::Require;
using rootplan::Sample;
using cmdlist32::Bind;
using scripttask32::Stage;
inline U plan,result,base,stageType;

inline void Register() {
    squad32::Register();
    squad32::CheckHelper(0x18e8240,0x9013e0,0x901400,0x901190,0x901420,0x9002e0,0x900310);
    squad32::CheckHelper(0x18e8254,0x900840,0x900850,0x900860,0x9011f0,0x900890,0x9008c0);
    squad32::CheckHelper(0x18e82cc,0x901000,0x901550,0x900f70,0x901250,0x900fa0,0x900fd0);
    squad32::CheckHelper(0x18e8344,0x9010a0,0x9010b0,0x9010c0,0x9012b0,0x9010f0,0x901120);
    for (U f:{0x1084420,0x1084440,0x10836b0,0x10836d0,0x1083710,0x1083730,
              0x1083770,0x1083790,0x10837d0,0xb661b0}) Call(f);
    result=Lookup(0x15629ec); base=Lookup(0x15607d4); plan=Lookup(0x155abf4);
    stageType=Lookup(0x151d28c);
    cmdlist32::FindList();
    Require(result && plan && base && stageType && Lookup(0x1539028));
}
inline void Finish() {
    for (U f:{0x10b5de0,0x10b5db0,0x10b5d50,0x10b5d20,0x10b5cc0,0x10b5c90,0x10b5c80,
              0x10b7120,0x10b7110}) Call(f);
    squad32::Finish();
}
inline U Create(U helper=0x901000) {
    U out[6]{};
    Call(helper,{0,0,0,0,0,P(out)},{0,0,0,P(out)});
    Require(out[0] && out[1]==plan && out[4]==1 && Word(out[0]+64)==38);
    return out[0];
}

struct Context {
    cmdlist32::Command commands[2];
    U outside=0xf8ed4321;
    U Command(U k) { return k ? commands[k-1].Addr():0; }
    template<class A> void BindContext(A& a,bool read,Stage& stage) {
        for (auto& c:commands) Bind(a,read,c.Addr(),cmdlist32::command);
        Bind(a,read,P(&outside),result);
        Bind(a,read,P(&stage),stageType);
    }
    void Fill(U p,Stage& stage,U platoon,U sim,const Sample& d) {
        Word(p+28)=platoon; Word(p+32)=sim; Word(p+36)=d.Phase();
        Word(p+40)=d.i/7%3==0 ? 0:d.i/7%3==1 ? p+60:P(&outside);
        for (U k=0;k<d.Size();++k) Call(0x7f9f00,{},{p+40,Command(d.Command(k))});
        Word(p+60)=d.Result(); Word(p+64)=d.Type();
        if (d.Attached()) {
            U thread=Call(0x408e30,{0,0,0,0,p,P(&stage)},{0});
            Word(thread+20)=d.Delay();
            if (d.Waiting()) Call(0x4087f0,{thread});
        }
    }
    void Verify(U p,Stage& stage,U platoon,U sim,const Sample& d,bool owned=false) {
        Require(p && Word(p)==0x13879e0 && Word(p+28)==platoon && Word(p+32)==sim);
        Require(Word(p+36)==d.Phase() && Word(p+60)==d.Result() && Word(p+64)==d.Type());
        Require(Word(p+40)==(d.i/7%3==0 ? 0:d.i/7%3==1 ? p+60:P(&outside)));
        auto* list=reinterpret_cast<cmdlist32::Vector*>(p+44);
        Require(list->Size()==d.Size());
        for (U k=0;k<d.Size();++k) Require(list->At(k)==Command(d.Command(k)));
        U t=Word(p+12);
        Require(!!t==d.Attached());
        if (t) {
            Require(Word(t+12)==P(&stage) && Word(t+16)==p && !Word(p+16) && bool(Word(p+20)&255)==owned);
            Require(Word(t+20)==d.Delay() && bool(Word(t+24)&255)==d.Waiting());
        }
        if (d.Resume()) {
            Require(Call(0x9009e0,{0,p})==0);
            Require(Word(p+64)==38 && !Word(p+36) && (Word(t+24)&255));
        }
    }
    ~Context() { for (auto& c:commands) Require(!c.head); }
};
} // namespace rootplan32
