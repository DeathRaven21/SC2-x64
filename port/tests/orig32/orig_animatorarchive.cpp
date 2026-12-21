#include "posearchive.h"
#include "command_list.h"
#include "script_task.h"
#include "unit_runtime.h"
#include "../animatorarchive_fixture.h"

namespace animatorarchive {
using namespace bvser32;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

struct Original {
    animarchive::PoseRegistry poses;
    unit32::Unit unit;
    alignas(8) U sim[0xb70/4]{0x1381b24};
    U events[17]{};
    U actorType,playerType,eventsType,indexed;
    Original() {
        unit32::RegisterUnits(false,false,false);
        if (!Lookup(0x152f59c)) Call(0xb5e520);
        for (U f:{0x1098040,0x1098090,0x1098220,0x10756e0,0x1075050,0x638f70,0x638f90,
                  0x106bc40,0x10755c0,0x10755e0,0x1075620,0x1075660,0x1075680,0x1075780,
                  0x1075700,0x1075070,0x107fdd0,0x1068490,0x10684b0,0x1068680,0x10686a0,0x1075880}) Call(f);
        for (U f:{0x716cb0,0x716ce0,0x71a920,0x716d10,0x716df0,0x716e20,0x71a980,0x716e50,
                  0x10758a0,0x10758e0,0x1075a80,0xb661b0}) Call(f);
        actorType=Lookup(0x154a9e4);
        eventsType=Lookup(0x1535b2c);
        playerType=bptest::Describe(0x154b0fc,0xe0);
        Check(Call(0x71a6e0)==playerType && eventsType && actorType);
        Check(Word(playerType+20)==0x716de0 && Word(playerType+28)==0x716dd0);
        Check(Word(playerType+24)==0x716d40 && Word(playerType+0x50)==0x71ad80);
        U vec=Call(0x71bd00);
        Check(vec==Lookup(0x154b12c));
        indexed=Call(Slot(vec,6),{0,vec});
        U p=New(0);
        Call(0x71ad80,{},{p});
    }
    ~Original() {
        bptest::ReleaseType(playerType);
        for (U f:{0x10aa960,0x10aa890,0x10aa860,0x10aa800,0x109e2a0,0x109e300,0x109dfa0,0x109df40,
                  0x10aa2a0,0x10aa660,0x10aa780,0x10aa720,0x10aa690,0x10aa6c0,0x10aa5d0,
                  0x10aa570,0x10aa540,0x10aa510,0x10aa4b0,0x10aa240,0x10aa600,0x10a4040}) Call(f);
    }
    U New(U i) {
        U out[6]{},ref[2]{};
        if (i%3) Call(i%3==1 ? 0x716d50:0x71ada0,{0,0,0,0,P(out)});
        else Call(0x716d40,{},{0,0,0,P(out)});
        U p=out[0];
        Check(p && out[1]==playerType && out[4]==1);
        Check(Word(p)==0x136be1c && !Word(p+0x80) && Word(p+0xb4)==~0u && Word(p+0xd4)==~0u);
        Call(0x71adb0,{p,0,0,0,P(ref)});
        Check(ref[0]==p && ref[1]==playerType);
        return p;
    }
    U Actor() {
        U result[6]{0,0,0,0,0,1};
        Call(0x712b80,{},{0,0,0,P(result)});
        U actor=result[0];
        Word(Word(actor)+8)=Word(Word(actor)+0x80)=0;
        return actor;
    }
    template<class A> void Bind(A& a,bool read) {
        cmdlist32::Bind(a,read,unit.Obj(),Lookup(0x1541984));
        cmdlist32::Bind(a,read,P(sim),Lookup(0x153feb4));
        cmdlist32::Bind(a,read,P(events),eventsType);
    }
    void Fields(U p,Sample s,U i,bool read) {
        auto slot=[&](U offset,U value) {
            if (read) Check(Word(p+offset)==value);
            else Word(p+offset)=value;
        };
        auto flag=[&](U offset,bool value) {
            if (read) Check(Byte(p+offset)==value);
            else Byte(p+offset)=value;
        };
        slot(0x74,s.Bit(i,0)?P(sim):0);
        flag(0x78,s.Bit(i,1));
        flag(4,s.Bit(i,2));
        slot(0x4c,s.Priority(i));
        if (read) Check(Word(p+0x80)==(s.Bit(i,3)?unit.Obj()+4:0));
        else Call(0x65a020,{p+0x80,s.Bit(i,3)?unit.Obj():0});
        if (read) Check(Word(p+0x88)==s.MaskSize(i));
        else Call(Slot(indexed,2),{0,indexed},{p+0x88,s.MaskSize(i)});
        for (U k=0;k<s.MaskSize(i);++k) {
            auto& bits=Word(Word(p+0x90)+4*(k/32));
            auto mask=1u<<(k%32);
            if (read) Check(bool(bits&mask)==s.Mask(i,k));
            else if (s.Mask(i,k)) bits|=mask;
            else bits&=~mask;
        }
        for (U k=0;k<4;++k) slot(0xb8+4*k,floats::Bits(s.Angle(i,k)));
        for (U k=0;k<8;++k) flag(0xc8+k,s.Bit(i,4+k));
        slot(0xb4,s.Control(i));
        slot(0xd4,s.Next(i));
        slot(0xd8,s.Serial(i));
        slot(0xd0,s.Events(i)?P(events):0);
    }
    void Save(FILE* file,actorser::Sample row) {
        Sample s(row);
        anires::sequence=s.k;
        animtest::Generate(s.k);
        Writer a(file);
        Bind(a,false);
        U actor=Actor(),nodes[2]{},owner[2]{};
        animarchive::Ref clip{};
        if (s.Clip()) animarchive::LoadClip(clip);
        for (U i=0;i<2;++i) {
            U p=nodes[i]=New(s.k+i);
            Word(p+0x70)=actor;
            if (clip.control) ++clip.control->strong;
            *reinterpret_cast<animarchive::Ref*>(p+0x9c)=clip;
            Fields(p,s,i,false);
            Call(0x713b90,{p,actor+16});
        }
        if (clip.control) Call(0x429250,{0,P(clip.control)});
        if (!s.mode) {
            U ref[]{actor,actorType};
            Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
        } else {
            cmdlist32::Bind(a,false,actor,actorType);
            if (s.mode==1) a.Write(actorType,reinterpret_cast<void*>(actor));
            else for (U p:nodes) {
                if (s.mode==2) Call(0x716de0,{},{P(&a),p,0,0});
                else if (s.mode==3) Call(0x71adf0,{p},{P(&a)});
                else Call(0x71b960,{P(&a)},{p});
            }
        }
        U first=nodes[0];
        if (s.k&1) Call(0x71bbe0,{0,0,0,0,0,P(&a)},{first+0x88,P(owner)});
        else Call(0x71bc80,{},{P(&a),first+0x88,P(owner)});
        switch (s.k%3) {
        case 0: Call(0x71bc20,{first+0xd0,P(&a)},{P(owner)}); break;
        case 1: Call(0x71bcd0,{first+0xd0,0,0,0,0,P(&a)},{P(owner)}); break;
        default: Call(0x71bd80,{Word(first+0xd0),P(&a)},{P(owner)});
        }
        Call(0x714760,{},{actor});
        Check(!Word(unit.Obj()+4));
    }
    void Load(FILE* file,actorser::Sample row) {
        Sample s(row);
        anires::sequence=s.k;
        animtest::Generate(s.k);
        Reader a(file);
        Bind(a,true);
        U actor=0,owner[2]{};
        if (!s.mode) {
            U info=Call(0xb66610,{},{P(&a),P(owner)});
            actor=Word(info);
            Word(info+16)=2;
        } else {
            actor=Actor();
            cmdlist32::Bind(a,true,actor,actorType);
            if (s.mode==1) a.Read(actorType,reinterpret_cast<void*>(actor));
            else for (U i=0;i<2;++i) {
                U p=New(s.k+i);
                Call(Slot(indexed,2),{0,indexed},{p+0x88,63});
                if (s.mode==2) Call(0x716dd0,{},{P(&a),p,0,0});
                else Call(s.mode==3 ? 0x71ade0:0x71b790,{P(&a),p});
                Call(0x713b90,{p,actor+16});
            }
        }
        U node=Word(actor+20),first=node-0x44;
        for (U i=0;i<2;++i) {
            Check(node!=actor+16);
            U p=node-0x44;
            Check(Word(p)==0x136be1c && Word(p+0x70)==actor && bool(Word(p+0x9c))==s.Clip());
            Check(Word(p+0x9c)==Word(first+0x9c) && Word(p+0xa0)==Word(first+0xa0));
            Fields(p,s,i,true);
            node=Word(node+4);
        }
        Check(node==actor+16);
        if (s.k&1) Call(0x71bb90,{P(&a)},{first+0x88,P(owner)});
        else Call(0x71bc50,{0,0,0,0,P(&a)},{first+0x88,P(owner)});
        U alias=~0u;
        if (s.k&1) Call(0x71bbd0,{P(owner),P(&a),0,0,0,P(&alias)});
        else Call(0x71bcc0,{P(owner),0,0,0,P(&a),P(&alias)});
        U ref[2]{};
        Check(Call(0x71be00)==eventsType && Call(0x71bdf0,{alias,0,0,0,P(ref)})==P(ref));
        Check(ref[0]==alias && ref[1]==eventsType);
        Check(alias==Word(first+0xd0) && Call(0x71bdb0,{},{P(ref)})==alias);
        Call(0x714760,{},{actor});
        Check(!Word(unit.Obj()+4));
    }
};
} // namespace animatorarchive

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    int result=actorser::Cases<animatorarchive::Original>(argc,argv,"animatorarchive32.tmp");
    scripttask32::Finish();
    return result;
}
