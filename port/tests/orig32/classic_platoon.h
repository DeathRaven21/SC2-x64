#pragma once
#include "attack_path_host.h"
#include "unit_weapon.h"
#include "../classic_platoon_fixture.h"

namespace classic {
using namespace platoon32;
struct Original : attackPath::Original {
    Scenario t;
    Platoon peer;
    U peerRoot[0x44/4]{};
    U attacker[0xb0/4]{},table[46]{},bp[0x3c0/4]{},clears=0;
    weaponunit32::Weapon gun;
    U slot=gun.Obj();
    int rank=0;
    static Original* Self() { return static_cast<Original*>(porder::Original::current); }
    static U __thiscall Parse(void* catalog,Category* out,const char* name) {
        std::printf("[%s] ",name);
        out->Init();out->helper=P(catalog);
        auto* self=Self();
        if (self->t.Match(self->rank++)) out->Add(34);
        return P(out);
    }
    static U __thiscall Lookup(void* rules,const char* name) {
        std::printf("[%s] ",name);
        if (!std::strcmp(name,"CARRIER")) return P(&Self()->capture);
        return porder::Original::LookupSet(rules,name);
    }
    static void __thiscall Desired(void* obj,U target) {
        Check(P(obj)==P(Self()->attacker) && !Word(target));
        ++Self()->clears;
    }
    explicit Original(Scenario s) : attackPath::Original(s.Scene()),t(s) {
        if (t.HasCarrier()) capture.Add(32);
        if (t.kind>=4 && t.kind<=6) rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        std::memcpy(table,reinterpret_cast<void*>(0x1367f84),sizeof table);
        table[9]=P(reinterpret_cast<void*>(Desired));
        attacker[0]=P(table);attacker[0x40/4]=actor;attacker[0x44/4]=slot;
        attacker[0x90/4]=P(&slot);attacker[0x94/4]=P(&slot)+4;
        Call(0x5aa410,{0,0,0,0,P(bp)+0x288});
        Word(P(bp)+0x84)=6;
        Word(slot+0x48)=P(bp);Word(slot+0x54)=actor;Word(slot+0x7c)=t.Armed()?127:0;
        Word(slot+0x10c)=1;Word(slot+0xc4)=Bits(t.Range());Word(slot+0xcc)=Bits(t.Range()*t.Range());
        Word(actor+0x848)=P(attacker);
        Word(actor+0x738)=t.Allowed()?~0u:0;
        Word(Word(platoon.At(0x38))+0x28)=t.Squad();
        if (t.Candidate()) {
            U e=units[2].Entity();
            Word(e+0x1a8)=P(foe);Word(e+0x184)=0;Word(e+0x14c)=1;
            Point p=t.Target();
            std::memcpy(reinterpret_cast<void*>(e+0xa8),&p,12);
            empty.Add(34);
            Point box[]={{p.x-.25f,p.y-.25f,p.z-.25f},{p.x+.25f,p.y+.25f,p.z+.25f}};
            space.Add(e,0x100);space.Update(e,&p,box);
        }
        Word(root+0x40)=t.kind;
        if (t.Merge()) {
            strategy[0xac/4]=3;
            peer.Init(world,"peer","AI","pattern");
            peer.At(0x34)=sim;peer.At(0x128)=army;peer.At(0x100)=P(peerRoot);
            peerRoot[0x40/4]=t.kind;peer.At(0x12c)|=1u<<24;
            owner[0x2c4/4]=world.army[0x2c4/4];
            U u=units[3].Obj();
            Word(u+0x18c)=0;Word(u+0x1b0)=army;
            std::memcpy(reinterpret_cast<void*>(u+0xb0),&attackPath::start,12);
            Word(u+0x35c)=Word(actor+0x35c);Word(u+0x358)=Word(actor+0x358);
            Word(types[3].Obj()+0x7f8)=~0u;
            Call(0x8421d0,{0,0,0,0,0,1},{peer.Obj(),u});
        }
        Check(!Call(0x9009e0,{0,root}));
        task=Word(Word(root+12)+16);
        auto squad=platoon.Get(1);
        Value(platoon.At(0x12c)>>24);Value((Word(squad+0x50)-Word(squad+0x4c))/40);
    }
    void TraceCommands() {
        Value(clears);
        Value(Word(units[3].Obj()+0x888)==platoon.Obj());
        peer.At(0x12c)&=0xffffff;
        Report();
    }
    bool CarrierBuild() {
        U child=Word(Word(root+12)+16);
        if (child==task) return false;
        Check(Word(child)==0x1384ee0 && Word(child+0x40)==actor+4);
        std::printf("Build ");
        return true;
    }
    bool Lift() {
        auto top=Word(Word(root+12)+16);
        if (top==task) return false;
        Check(Word(top)==0x1387bdc);
        std::printf("L ");
        for (U off=0x40;off<0x64;off+=4) Value(Word(top+off));
        return true;
    }
    void Finish() {
        peer.At(0x100)=0;
        Close();
        U count=Word(db+12);
        for (U i=0;i<count;++i) {
            U c=Call(0x7ebdc0,{0,0,0,0,db},{0x80000000u+i});
            Check(c);
            bool queued=false;
            for (auto& q:queues) for (U j=0;j<q.values.Size();++j) if (q.values.At(j)==c) queued=true;
            if (!queued) Call(0x7f3070,{0,c},{1});
        }
        if (t.Candidate()) space.Remove(units[2].Entity());
        Call(0x5a7c20,{P(bp)+0x288});
    }
};
} // namespace classic
