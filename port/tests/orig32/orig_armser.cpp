#include "posearchive.h"
#include "command_list.h"
#include "script_task.h"
#include "unit_runtime.h"
#include "../armser_fixture.h"

namespace armser {
using namespace bvser32;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Original {
    animarchive::PoseRegistry poses;
    unit32::Unit unit;
    alignas(8) U sim[0xb70/4]{0x1381b24};
    U actorType,armType,baseType;
    Original() {
        unit32::RegisterUnits(false,false,false);
        for (U f:{0x1098040,0x1098090,0x1098220,0x10756e0,0x1075050,0x638f70,0x638f90,
                  0x106bc40,0x10755c0,0x10755e0,0x1075620,0x1075660,0x1075680,0x1075780,
                  0x1075700,0x1075070,0x107fdd0,0xb661b0}) Call(f);
        for (U f:{0x70d060,0x70e350,0x70d090,0x70d030,0x713580,0x714030,0x7135b0,0x713550,
                  0x712b20,0x712af0,0x712b50,0x713d30,0x712c60,0x712c30,0x712c90,0x713d90,
                  0x712fd0,0x712fa0,0x713000,0x712fa0,0xb661b0}) Call(f);
        actorType=bptest::Describe(0x154a9e4,0x18);
        baseType=bptest::Describe(0x1549db8,0x80);
        armType=bptest::Describe(0x1542484,0xb8);
        U ops[26]{};
        for (U f:{0x70e330,0x70e3b0,0x70e3c0}) Call(f,{P(ops)});
        for (U i:{18u,20u,21u,23u}) Check(ops[i]==Word(armType+4*i));
        U scratch[26]{};
        Call(0x712f50,{P(scratch)});Check(scratch[3]==2);
        Call(0x712f10,{0,0,0,0,P(scratch)});Check(scratch[0]==0x131f4a4);
        Check(Word(baseType+0x14)==0x713540 && Word(baseType+0x1c)==0x713530);
        Check(Word(armType+0x14)==0x70d010 && Word(armType+0x1c)==0x70d000);
    }
    ~Original() {
        for (U t:{armType,baseType,actorType}) bptest::ReleaseType(t);
        for (U f:{0x10aa2a0,0x10aa660,0x10aa780,0x10aa720,0x10aa690,0x10aa6c0,
                  0x10aa5d0,0x10aa570,0x10aa540,0x10aa510,0x10aa4b0,0x10aa240,0x10aa600,
                  0x10a4040}) Call(f);
    }
    U Actor() {
        U result[6]{0,0,0,0,0,1};
        Call(0x712b80,{},{0,0,0,P(result)});
        U actor=result[0];
        Word(Word(actor)+8)=Word(Word(actor)+0x80)=0;
        return actor;
    }
    template<class A> void Bind(A& a,bool reading) {
        cmdlist32::Bind(a,reading,unit.Obj(),Lookup(0x1541984));
        cmdlist32::Bind(a,reading,P(sim),Lookup(0x153feb4));
    }
    U NewArm(U actor,Sample s,U i) {
        U ref[2]{},alias[2]{};
        Call(0x70e3d0,{},{P(ref)});
        U m=ref[0];
        Call(0x7162a0,{m,0,0,0,P(alias)});
        Check(alias[0]==m && alias[1]==armType && Call(0x715400,{},{P(alias)})==m);
        Check(Call(0x716660)==Lookup(0x154aa28) && Call(0x716680)==Lookup(0x154aa28));
        Word(m+0x70)=actor;
        Word(m+0x74)=s.Bit(i,0)?P(sim):0;
        Byte(m+0x78)=s.Bit(i,1);
        Byte(m+4)=s.Bit(i,2);
        Word(m+0x4c)=s.Priority(i);
        for (U j=0;j<s.Bones(i);++j) {
            U record[]{U(s.Index(i,j)),s.Data(i,j)};
            Call(0x713c00,{m+0x50,0,P(record)});
        }
        Call(0x65a020,{m+0x80,s.Bit(i,3)?unit.Obj():0});
        for (U j=0;j<8;++j) Word(m+(j<2?0x88:0x90)+4*j)=floats::Bits(s.Angle(i,j));
        Word(m+0x90)=s.Aim(i);
        Byte(m+0x94)=s.Bit(i,4);Byte(m+0xb0)=s.Bit(i,5);
        // The archive preserves ring order even if the priority field changes.
        U head=actor+0x10;
        if (i==0) {
            Check((Call(0x713b50,{head})&255) && (Call(0x714100,{head})&255));
            Call(0x713b60,{m,head});
            Call(0x7140d0,{m+0x44,head});
        }
        if (i==1) Call(0x713b90,{m,head});
        else if (i==2) Call(0x7140a0,{m+0x44,head});
        else Call(0x713c70,{P(&head)},{m});
        return m;
    }
    void Save(FILE* file,actorser::Sample row) {
        Sample s(row);
        Writer a(file);
        Bind(a,false);
        U actor=Actor(),owner[2]{},ref[]{actor,actorType},arms[5]{};
        for (U i=0;i<s.Count();++i) arms[i]=NewArm(actor,s,i);
        if (s.mode==0) Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
        else {
            cmdlist32::Bind(a,false,actor,actorType);
            if (s.mode==1) a.Write(actorType,reinterpret_cast<void*>(actor));
            else if (s.mode==2) Call(0x712cc0,{actor,P(&a)});
            else {
                for (U i=0;i<s.Count();++i)
                    Check(Call(0x7147e0,{P(owner),arms[i]},{P(&a)})==P(&a));
                Call(0x714810,{P(owner),P(&a)});
            }
        }
        U cursor{},limit{},head=actor+16;
        Call(0x713b30,{P(&cursor),head});Call(0x713b40,{P(&limit),head});
        for (U i=0;i<s.Count();++i) {
            Check(Call(0x713cc0,{P(&cursor),0,P(&limit)}));
            Check(Call(0x713c50,{P(&cursor)})==arms[i] && Call(0x713c60,{P(&cursor)})==arms[i]);
            Call(0x713c40,{P(&cursor)});
            U alias[]{arms[i],armType};
            Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(alias),1,P(owner)});
        }
        Check(!Call(0x713cc0,{P(&cursor),0,P(&limit)}));
        U m=arms[0];
        switch (s.k%6) {
        case 0:case 1: Call(s.k%6?0x70e6c0:0x70e550,{m,0,0,0,0,P(&a)});break;
        case 2:case 3: Call(s.k%6==2?0x714a10:0x7154e0,{m},{P(&a)});break;
        case 4:
            Call(0x716470,{0,0,0,0,0,P(&a)},{m,P(owner)});
            Call(0x7164e0,{0,0,0,0,0,P(&a)},{m+0x50,P(owner)});
            break;
        default:
            Call(0x716580,{},{P(&a),m,P(owner)});
            Call(0x716620,{},{P(&a),m+0x50,P(owner)});
        }
        Call(0x714760,{},{actor});
        Check(!Word(unit.Obj()+4));
    }
    void Load(FILE* file,actorser::Sample row) {
        Sample s(row);
        Reader a(file);
        Bind(a,true);
        U actor=0,owner[2]{};
        if (!s.mode) {
            U info=Call(0xb66610,{},{P(&a),P(owner)});
            actor=Word(info);Word(info+16)=2;
        } else {
            cmdlist32::Bind(a,true,actor=Actor(),actorType);
            if (s.mode==1) a.Read(actorType,reinterpret_cast<void*>(actor));
            else if (s.mode<4) Call(0x712d40,{},{actor,P(&a)});
            else for (;;) {
                U m=~0u;
                Call(0x714840,{P(owner),0,0,0,0,P(&a)},{P(&m)});
                if (!m) break;
                U head=actor+0x10;
                Word(m+0x44)=Word(head);Word(m+0x48)=head;
                Word(Word(head)+4)=m+0x44;Word(head)=m+0x44;
            }
        }
        U next=Word(actor+20);
        for (U i=0;i<s.Count();++i) {
            U info=Call(0xb66610,{},{P(&a),P(owner)});
            U m=Word(info);
            Check(m+0x44==next && Word(info+4)==armType && Word(info+16)==2);
            Check(Word(m+0x70)==actor && Word(m+0x74)==(s.Bit(i,0)?P(sim):0));
            Check(Word(m+0x80)==(s.Bit(i,3)?unit.Obj()+4:0));
            Check(Word(m+0x54)-Word(m+0x50)==8*s.Bones(i));
            for (U j=0;j<s.Bones(i);++j) {
                U p=Word(m+0x50)+8*j;
                Check(Word(p)==U(s.Index(i,j)) && Word(p+4)==s.Data(i,j));
            }
            for (U j=0;j<8;++j) Check(Word(m+(j<2?0x88:0x90)+4*j)==floats::Bits(s.Angle(i,j)));
            Check(Word(m+0x4c)==U(s.Priority(i)) && Word(m+0x90)==U(s.Aim(i)));
            Check(Byte(m+0x94)==s.Bit(i,4) && Byte(m+0xb0)==s.Bit(i,5));
            Emit(Byte(m+4));Emit(Byte(m+0x78));Emit(Word(m+0x4c));
            next=Word(next+4);
        }
        Check(next==actor+16);
        U m=Word(actor+20)-0x44;
        switch (s.k%6) {
        case 0:case 1: Call(s.k%6?0x70e6b0:0x70e540,{P(&a),m});break;
        case 2:case 3: Call(s.k%6==2?0x714a00:0x7154d0,{m},{P(&a)});break;
        case 4:
            Call(0x7163e0,{P(&a)},{m,P(owner)});
            Call(0x716430,{P(&a)},{m+0x50,P(owner)});
            break;
        default:
            Call(0x716550,{0,0,0,0,P(&a)},{m,P(owner)});
            Call(0x7165f0,{0,0,0,0,P(&a)},{m+0x50,P(owner)});
        }
        Call(0x714760,{},{actor});
        Check(!Word(unit.Obj()+4));
    }
};
} // namespace armser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    int result=actorser::Cases<armser::Original>(argc,argv,"armser32.tmp");
    scripttask32::Finish();
    return result;
}
