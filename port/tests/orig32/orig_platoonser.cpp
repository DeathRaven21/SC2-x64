#include "platoon_archive.h"

namespace platoonser {
using namespace platoon32archive;

struct Original {
    References refs;
    static void Register() {
        platoon32archive::Register();
        bptest::Describe(0x154199c,0x150);
        Require(Call(0x849720,{0,0x18e3e64})==group);
        Require(Call(0x849780,{0,0x18e3edc})==group);
        U counter=Call(0x8497c0)+0x24;
        Require(!Word(counter) && Call(0x8493b0,{},{3})==3 && Word(counter)==1);
        Call(0x8493d0);
        Require(!Word(counter));
        U p=Create(0x84a1d0),ref[2]{};
        Require(Word(counter)==1);
        Require(Call(0x84a1e0,{p,0,0,0,P(ref)})==P(ref));
        Require(ref[0]==p && ref[1]==group);
        Call(0x84a1b0,{},{p});
    }
    static void Finish() {
        Require(!Word(Call(0x8497c0)+0x24) && !Word(Call(0x901310)+0x24));
        platoon32archive::Finish();
    }
    static void Transfer(U a,U army,const Sample& d,bool read) {
        if (d.Owned()) {
            U owner[2]{};
            if (read) {
                U p=0,empty=1;
                Require(Call(0x817df0,{P(owner),0,0,0,0,a},{P(&p)})==a && p);
                U& last=Word(army+0x2c4);
                Require(last<Word(army+0x2c8));
                Word(last)=p;last+=4;
                Require(Call(0x817df0,{P(owner),0,0,0,0,a},{P(&empty)})==a && !empty);
            } else {
                Require(Call(0x817e60,{P(owner),At(army,0)},{a})==a);
                Require(Call(0x817e60,{P(owner),0},{a})==a);
            }
            return;
        }
        U p=d.Army()?army:At(army,0);
        U type=d.Army()?armyType:group;
        if (d.i%5==4) Call((read?0x84a210:0x84a220)+(d.i&1 ? 0x590:0),{p},{a});
        else if (d.i%5==3) Call(read?0x849120:0x849130,{},{a,p,0,0});
        else if (read) Call(0xb66560,{type,0,0,0,a},{p,0});
        else Call(0xb66df0,{a,0,0,0,type},{p,0});
    }
    static void CheckVector(U s,U count) {
        U slots[12]{},v=P(slots);
        if (count&1) Call(0x8493f0,{v});
        else Call(0x8499a0,{v,v+16});
        Require(slots[0]==v+16 && slots[2]==v+48 && slots[3]==slots[0]);
        for (U i=0;i<count;++i) Call(0x8494b0,{v,0,P(&s)});
        Require(Call(0x849440,{v})==slots[0] && Call(0x849450,{v})==slots[0]+4*count);
        Require(Call(0x849460,{v})==slots[0] && Call(0x849470,{v})==slots[1]);
        for (U i=0;i<count;++i) Require(Word(slots[0]+4*i)==s);
        U reset[]{0x849410,0x849480,0x8499b0};
        Call(reset[count%3],{0,0,0,0,v});
        Require(slots[0]==slots[1] && slots[0]==v+16 && slots[2]==v+48);
    }
    void Write(FILE* file,U i) {
        Sample d{i};
        armyserde32::Army army;
        Stage stage;
        Word(army.p+0x268)=P(&refs.refs.sim);
        for (U k=0;k<d.Count();++k) refs.Fill(Add(army.p),army.p,stage,d.Group(k));
        Writer a(file);
        refs.BindAll(a,army.p,stage,false);
        if (!d.Army() && !d.Owned()) Bind(a,false,At(army.p,0),group);
        if (d.StageFirst()) a.Write(rootplan32::stageType,&stage);
        Transfer(P(&a),army.p,d,false);
        if (!d.StageFirst()) a.Write(rootplan32::stageType,&stage);
        if (d.Count() && squadser::Sample{d.Group(0).i}.Count()) {
            U owner[2]{},s=Word(Word(At(army.p,0)+0x38));
            CheckVector(s,i%30);
            U words[0x60/4]{},p=P(words);
            Call(0x83fe70,{},{p});
            refs.refs.Fill(p,{d.Group(0).i},0);
            Call(0x84a680,{p},{P(&a)});
            Call(0x83ffd0,{0,0,0,0,p});
            Require(Call(0x84a970,{P(owner),s},{P(&a)})==P(&a));
        }
        stage.Destroy();
    }
    void Read(FILE* file,U i) {
        Sample d{i};
        armyserde32::Army army;
        Stage stage;
        Reader a(file);
        refs.BindAll(a,army.p,stage,true);
        if (!d.Army() && !d.Owned()) Bind(a,true,Add(army.p),group);
        if (d.StageFirst()) a.Read(rootplan32::stageType,&stage);
        Transfer(P(&a),army.p,d,true);
        if (!d.StageFirst()) a.Read(rootplan32::stageType,&stage);
        Require((Word(army.p+0x2c4)-Word(army.p+0x2c0))/4==d.Count());
        if (d.Count() && squadser::Sample{d.Group(0).i}.Count()) {
            U words[0x60/4]{},p=P(words),owner[2]{};
            Call(0x83fe70,{},{p});
            Call(0x84a670,{p},{P(&a)});
            refs.refs.Check(p,{d.Group(0).i},0);
            Call(0x83ffd0,{0,0,0,0,p});
            U next=Call(0xb66610,{},{P(&a),P(owner)});
            Require(Word(next)==Word(Word(At(army.p,0)+0x38)));
        }
        for (U k=0;k<d.Count();++k) refs.Verify(At(army.p,k),army.p,stage,d.Group(k));
        stage.Destroy();
    }
};
} // namespace platoonser

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<platoonser::Original>(argc>1 ? std::atoi(argv[1]):512,"platoonser32.tmp");
}