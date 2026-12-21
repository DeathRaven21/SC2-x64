#include "posearchive.h"
#include "command_list.h"
#include "script_task.h"
#include "../actorser_fixture.h"

namespace actorser {
using namespace bvser32;
struct Original {
    animarchive::PoseRegistry poses;
    U type;
    Original() {
        for (U f:{0x1098040,0x1098090,0x1098220,0x10756e0,0x1075050,0x638f70,0x638f90,
                  0x106bc40,0x10755c0,0x10755e0,0x1075620,0xb661b0}) Call(f);
        type=bptest::Describe(0x154a9e4,0x18);
        Check(type==Call(0x714520) && Word(type+0x18)==0x712b80 && Word(type+0x50)==0x714760);
        Check(Lookup(0x153e778)==0x1938d78 && Call(0x7168d0)==0x1938d78);
        U tmp[4]{};
        Check(Call(0x713cd0,{0,23,0,0,P(tmp)})==P(tmp));
        Check(tmp[2]-tmp[1]==23*12 && Call(0x713d20,{17,P(tmp)})==tmp[1]+17*12);
        Call(0x713cf0,{0,0,0,0,P(tmp)});
        Check(!tmp[1] && !tmp[2] && !tmp[3]);
        Call(0x714760,{},{0});
        Call(0x10aa540);
        Call(0x10aa510);
        Call(0x713d30); Call(0x712c30);Call(0xb661b0);
        Call(0x10aa540); Call(0x713d90);Call(0xb661b0);
    }
    ~Original() {
        bptest::ReleaseType(type);
        U temp[26]{};
        Call(0xb5cb00,{0,P(temp)});
        temp[0]=Word(type);
        Call(0x714d70,{0,0,0,0,P(temp)});
        Check(temp[0]==0x131f4a4);
        for (U f:{0x10aa540,0x10aa510,0x10aa4b0,0x10aa240,0x10aa600,0x10a4040}) Call(f);
    }
    U New(U mode) {
        U result[6]{0,0,0,0,0,1};
        if (!mode) Call(0x712b80,{},{0,0,0,P(result)});
        else Call(mode==1?0x712b90:0x714780,{0,0,0,0,P(result)});
        Check(result[1]==type && result[0] && result[5]==1 && result[4]==1);
        U temp[2]{};
        Call(0x714790,{result[0],0,0,0,P(temp)});
        Check(temp[0]==result[0] && temp[1]==type && Call(0x7168f0,{},{P(temp)})==temp[0]);
        return result[0];
    }
    void Save(FILE* file,const Sample& s) {
        Writer a(file);
        U actor=New(s.mode);
        // The original blank pose constructor leaves +8 and +80 untouched.
        Word(Word(actor)+8)=Word(Word(actor)+0x80)=0;
        Word(Word(actor)+0x28)=floats::Bits(s.Scale(0));
        Word(Word(actor)+0x2c)=floats::Bits(s.Time(0));
        if (s.Previous()) {
            if (s.Same()) Call(0x712360,{actor,0,0,0,actor},{actor});
            else {
                U p=Call(0xefe00e,{},{0x84});
                Call(0x5fd3b0,{},{p});
                Word(p+8)=Word(p+0x80)=0;
                Call(0x714ef0,{0,0,0,0,p,actor+8});
                Word(p+0x28)=floats::Bits(s.Scale(1));
                Word(p+0x2c)=floats::Bits(s.Time(1));
            }
        }
        if (!s.Current()) {
            U null[2]{};
            Call(0x712360,{P(null),0,0,0,actor},{actor+8});
        }
        U owner[2]{},ref[]{actor,type};
        if (!s.mode) Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
        else {
            cmdlist32::Bind(a,false,actor,type);
            if (s.mode==1) a.Write(type,reinterpret_cast<void*>(actor));
            else if (s.mode==2) Call(0x712c20,{},{P(&a),actor,0,0});
            else Call(s.mode==3?0x7147d0:0x7150c0,{P(&a),0,0,0,actor});
        }
        for (U slot:{actor,actor+8}) {
            Call(0x7163b0,{slot,0,0,0,P(ref)});
            Check(ref[0]==slot && ref[1]==0x1938d78);
            Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),1,P(owner)});
            Call(0x715490,{slot,P(owner)},{P(&a)});
            Call(0x715820,{slot,P(owner),0,0,0,P(&a)});
            Call(0x716260,{P(owner),Word(slot)},{P(&a)});
        }
        Call(0x7164b0,{P(&actor),P(owner)},{P(&a)});
        Call(0x7165d0,{P(&actor),P(owner),0,0,0,P(&a)});
        Call(0x7168a0,{P(owner),actor},{P(&a)});
        Call(0x714760,{},{actor});
    }
    void Load(FILE* file,const Sample& s) {
        Reader a(file);
        U actor=0,owner[2]{};
        if (!s.mode) {
            U info=Call(0xb66610,{},{P(&a),P(owner)});
            Check(Word(info+4)==type);
            actor=Word(info);Word(info+16)=2;
        } else {
            actor=New(s.mode);
            cmdlist32::Bind(a,true,actor,type);
            if (s.mode==1) a.Read(type,reinterpret_cast<void*>(actor));
            else if (s.mode==2) Call(0x712c10,{},{P(&a),actor,0,0});
            else Call(s.mode==3?0x7147c0:0x7150b0,{P(&a),0,0,0,actor});
        }
        Check(Word(actor+16)==actor+16 && Word(actor+20)==actor+16);
        Check(bool(Word(actor))==s.Current() && bool(Word(actor+8))==s.Previous());
        Check((Word(actor) && Word(actor)==Word(actor+8))==s.Same());
        U i=0;
        for (U slot:{actor,actor+8}) {
            U p=Word(slot),alias{};
            Check(Word(Call(0xb66610,{},{P(&a),P(owner)}))==slot);
            Call(0x715440,{P(owner),0,0,0,P(&a),P(&alias)});
            Check(alias==p);
            Call(0x7157e0,{P(owner),P(&a),0,0,P(&alias)});
            Check(alias==p);
            Call(0x716220,{P(owner),0,0,0,P(&a),P(&alias)});
            Check(alias==p);
            Emit(p?Word(Word(slot+4)+4):0);
            if (p) {
                U source=s.Same()?0:i;
                Check(Word(p+0x28)==floats::Bits(s.Scale(source)) && Word(p+0x2c)==floats::Bits(s.Time(source)));
            }
            ++i;
        }
        for (int j=0;j<3;++j) {
            U alias{};
            if (!j) Call(0x716840,{P(owner),0,0,0,P(&a),P(&alias)});
            else if (j==1) Call(0x716420,{P(owner),P(&a),0,0,0,P(&alias)});
            else Call(0x7165c0,{P(owner),0,0,0,P(&a),P(&alias)});
            Check(alias==actor);
        }
        Call(0x714d50,{0,0,0,0,actor});
    }
};
} // namespace actorser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    int result=actorser::Cases<actorser::Original>(argc,argv,"actorser32.tmp");
    scripttask32::Finish();
    return result;
}
